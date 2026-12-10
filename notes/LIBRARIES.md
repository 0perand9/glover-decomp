# The libraries as separate builds (feat/libsplit, 2026-12-10)

The owner: "separate libultra into a new build that then gets imported by the
main glover project. do for all projects like this so it builds more like real
software." Until this branch one Makefile compiled everything under `src/` and
`linker_scripts/rom.ld` named every object one by one. Glover was a game linked
against prebuilt libraries; the tree now builds it that way. Each library is
its own component with its own build file, producing a static archive, and the
link takes the game's objects plus the archives. The ROM stays byte-identical
at every step.

## What the evidence says about the grouping

**libaudio and the sprite library are members of libultra, not libraries of
their own.** The member list of the SDK's own `libultra_d.a` (2.0I, in
`ultralib/base/I/libultra_d.txt`; structure only) holds, in this order: gu,
os, debug (`assert.o` at member 108), the audio objects (`drvrNew.o` at 117
through `synallocfx.o`), the sprite objects (`color.o` 218 through
`sprite.o` 224), io, libc. There is no separate `libaudio.a` or `libsp.a` in
that SDK. Glover's ROM agrees, and is the stronger witness: its library
`.text` runs gu, os, audio (with `debug/assert.c` linked *among* the audio
objects, between `env.c` and `filter.c`), sprite, io (with `os/getthreadpri.c`,
`os/jammesg.c` and three more `os/` objects (`resetglobalintmask.c`,
`setglobalintmask.c`, `yieldthread.c`) among the io ones), libc. Objects
of one archive interleave like that; objects of two archives do not. So:
`libultra_d.a` holds os, io, gu, libc, debug, libaudio and sp. The private
headers stay private to it (`synthInternals.h`, `osint.h`, `piint.h`, ...).
`notes/SDK_REFERENCES.md` already records that Glover linked the debug
variant, so the archive is `libultra_d.a`.

The rest:

* **libgcc** -- `__divdi3`, `__udivdi3`, `__udivmoddi4`, `__umoddi3`: the
  compiler runtime, `libgcc.a`. Assembled differently from the SDK (gas -O1,
  measured; Makefile comment), consistent with a separately built archive.
* **libsn** -- SN Systems' PC file-server/debugger client `libsn.c` and its
  hand-written `exception.s`: `libsn.a`. The SN *linker's* debris
  (`linker_debris.s`) is not libsn's: it is output of the link step and
  belongs to the ROM.
* **the IDO audio driver** -- `sequencer.c`, `audiomgr.c`, `synth.c`, built
  by IDO 7.1 (`notes/IDO_AUDIO.md`): its own archive with its own toolchain.
  The ROM names no file or library here; the name `libaudiodrv.a` is ours.
* **the RSP microcode** -- rspboot, gspF3DEX_fifo, gspSprite2D, aspMain
  (armips). The SDK shipped microcode as linkable *objects* (`rspboot.o`,
  `aspMain.o`, `gspF3DEX.fifo.o` in `/usr/lib/PR`), named on the link line,
  not as an archive. The component builds the four objects into
  `build/lib/ucode/`; the layout names them as files.
* **the game** -- `src/game/*.c`, compiled against its own headers and the
  libraries' public headers.
* **the ROM** -- the top level: the cartridge header (`src/header.s`), IPL3
  (extracted), crt0 (`src/entry.s`), the game's objects, the archives, the
  linker debris (`src/linker_debris.s`, moved from `src/sn/`), the unowned
  `.bss` (`src/bss_unowned.s`) and the asset pack, laid out by
  `linker_scripts/rom.ld`.

## Layout

    lib/
      libultra/        -> build/lib/libultra_d.a
        Makefile       the library's build file (sources, flags, archive)
        include/       public: PR/*.h, common.h (the ultratypes role),
                       assert.h, stdarg.h, stddef.h, stdlib.h, string.h
        src/os io gu libc debug libaudio sp
                       sources, each private header beside its users
      libgcc/          -> build/lib/libgcc.a       src/*.c
      libsn/           -> build/lib/libsn.a        include/libsn.h, src/libsn.c, src/exception.s
      audiodrv/        -> build/lib/libaudiodrv.a  include/sequencer.h,
                                                   src/{sequencer,audiomgr,synth}.c,
                                                   src/{synth,audiomgr}.h (private)
      ucode/           -> build/lib/ucode/*.o      src/{rspboot,gspF3DEX_fifo,gspSprite2D,aspMain}.s
    src/game/          the game
    src/header.s src/entry.s src/bss_unowned.s src/linker_debris.s    the ROM's own
    include/           the game's headers (types.h, the module headers)
    tools/asm/macro.inc  the assembler's macros (glabel, ...): splat
                       generates it, every hand-written .s includes it and
                       tools/asm_processor.py puts `.include "macro.inc"` at
                       the top of every C object's assembly, so it belongs to
                       the toolchain, not to a component (planned for
                       libultra's include/; moved on finding that)

libaudio keeps its directory name, `libultra/src/libaudio/`, because the IDO
driver's sources include `"libaudio/synthInternals.h"` and no source text
changes on this branch.

Every move is a `git mv`.

## The build files

**One build file per library, `lib/<name>/Makefile`, which is both a
fragment and an entry point.** The top-level Makefile sets `GLOVER_TOP` and
includes each library's Makefile, so the whole tree is ONE make graph: header
-> object -> archive -> ELF dependencies are exact, `-j` is safe, and no stale
archive survives a header edit (the classic failure of recursive make). Run
on its own (`make -C lib/libultra`, `GLOVER_TOP` unset) the same file hands
the goal to the top level, which builds that library's objects and archive
and nothing else (`make libultra` there does the same). So each library
builds on its own, and the flags, sources and archive rule live with it.

What each library's file holds: its source list (in the ROM's member order),
its include path (its public `include/`, private headers beside the sources,
and the public `include/` of any library it uses), its per-object flags (the
SDK cc1 flags and `fixup_asm.py --sdk` options, `SDK_COMM_IN_ORDER`, the IDO
flags, armips), and its archive rule. The top level keeps what is shared --
the toolchain, the cc1 -> fixup -> gas pipeline, the archive recipe -- plus
the game's per-file flags, the link and the checks.

**Archives.** Objects keep their names in `build/` (the source path plus
`.o`: `build/lib/libultra/src/io/vimgr.c.o`), so `objcheck` and every tool
that names an object keep working with re-keyed paths. The archive recipe
stores each under the SDK's member name, the source's stem plus `.o`
(`vimgr.o`, `sqrtf.o`), in the ROM's order, deterministically (`ar rcsD`),
and **fails if two members of one archive would share a name** (none do
today: the stems under each library are unique, and so are the SDK's).

## How the layout references members

GNU ld's `archive:member` file spec, with the same gap rule as before:

    . = ALIGN(16); build/lib/libultra_d.a:vimgr.o(.text);
    build/lib/libultra_d.a:vimgr.o(.bss COMMON .scommon);

Such a statement does not open a file; it matches sections of a member that
the link has loaded. The archives are on the ld command line after the
scripts, in dependency order (`libaudiodrv.a libsn.a libultra_d.a libgcc.a`),
and ld loads a member because something references it -- ordinary archive
semantics, no `--whole-archive`. A member nothing references is not loaded,
and its absence shows at once (`verify`, and `link_fill.py --check` for the
debris behind it). Prototyped on libgcc before the plan was written: the
four members load by reference and the image is byte-identical.

Load order does not matter for placement (every section is placed by name),
and the one thing it could change -- which object holds a COMMON symbol that
several objects declare -- does not arise: the 11 COMMON symbols in the
build are each declared by exactly one object (measured with nm over every
object). `SUBALIGN(1)`, the `ALIGN(16)` statements, the debris, the
per-object `.bss COMMON .scommon` statements, `-G 0 --sort-common=ascending`
are unchanged.

`O_FILES` (what the Makefile builds for the link) is still read from the
layout, as the plain `build/...o` file statements; archive members come from
the archives, which are explicit prerequisites of the ELF.

## Tools

One small module, `tools/components.py`, knows the components (library ->
directory, archive) and turns any spelling of a library object -- the
layout's `archive:member`, the map's `archive(member)`, the object path, the
source path -- into the object path and back. Everything that read
`build/src/...` paths for library objects goes through it: verify (map
attribution), link_fill, layout_check, progress, objcheck, symcheck (ELF
only: unchanged), var.py, rename.py, callgraph.py, magic.py,
tools/refactor/files.{tsv,py}, tools/demotest/layout.py. glover.yaml's
segment names become the repository paths (`src_path: .`), so splat's
object names are the build's own and layout_check compares them directly.

## Risks, and how each is checked

* A member not loaded (nothing references it): verify fails loudly; fix by
  finding the reference the original had, not by `--whole-archive`.
* `__FILE__`/paths: the asserting SDK objects carry `#line N "file.c"`, so
  moving them changes no string; verify and objcheck prove it per object.
* Include resolution changing under the new include paths (a header found in
  a different directory): objcheck per object, verify for the ROM.
* `.bss`: symcheck against the ELF from before the branch (0 moved, 0
  missing), since verify cannot see it.
* Tool drift: each step runs verify (layout-check included), objcheck,
  symcheck, `var.py check`, demotest-quick.

## Cross-component includes

1. **libsn included game headers** -- resolved (owner, 2026-12-10). The
   host memory map is SN's: `src/game/memmap.c` became
   `lib/libsn/src/memmap.c`, a member of libsn.a (placed where it always
   was: libsn.a:memmap.o in rom.ld; the run-1 `$Revision` inference moved
   with it), `memmap.h` is private to libsn and declares the `MemRegion`
   typedef itself (gone from the game's types.h and types.tsv), and
   `libsn.h` takes its scalar types from libultra's `common.h`. libsn's
   include path is its own `include/` and libultra's; no game header.
   (memmap's .data sits behind the game's acostab/atantab tables, not next
   to libsn.o's; its .rodata pair is next to libsn.o's. The layout keeps
   both as they are.)
2. **The IDO driver includes a libultra private header** -- accepted by the
   owner (2026-12-10) as a real dependency:
   `"libaudio/synthInternals.h"` (in its sources and its private
   `synth.h`/`audiomgr.h`). Its include path therefore has
   `lib/libultra/src`. The driver uses the synthesizer's internal records,
   which the public `PR/libaudio.h` does not declare, so this is a real
   dependency of the original code on libultra internals, not an artefact.

## As built (feat/libsplit, every step byte-identical)

Commits, each verified with `rm -rf build; make verify` (identical,
layout-check), `make objcheck` (185 objects, keys re-keyed, digests
unchanged), `make symcheck` against the ELF from before the branch (3395
names, 0 moved, 0 missing), `notes/reconcile/var.py check`, `make
demotest-quick`: the plan; libgcc (and the shared pieces); libsn (and the
debris to the ROM); ucode; audiodrv; libultra; tools and docs.

For libultra the per-object flags moved as one block in their order; a dry
run of the 142 objects before and after gives the same cc1, fixup_asm, gas
and awk commands apart from -I flags.

Member names are ours where they differ from the SDK's: `drvrnew.o` (the
SDK's is `drvrNew.o`); the source names did not change.

`make -C lib/<name>` builds that library's objects and archive and nothing
else (checked from an empty build/ for each). The game's dependency files
name no header under any `lib/*/src/`: it sees only public headers.

## For the owner

1. **libsn includes game headers** (above, "Cross-component includes" 1).
2. **The IDO driver includes libultra's private synthInternals.h** (2.).
3. **Five SDK sources name their old stripped-copy path.** env.c (twice),
   reverb.c, save.c, synthesizer.c and sprite.c switch the file name back
   after an assert's `#line N "env.c"` with `#line M
   "build/src/libaudio/env.stripped.c"` -- the path the build used to put
   the stripped copy at, which gas insists on (its file slot 1 must keep one
   name). Source text did not change on this branch, so those five objects
   keep their stripped copy at the old path (`STRIPPED`, set in
   lib/libultra/Makefile; build/ only). Fix: respell the six directives to
   the new path, `build/lib/libultra/src/libaudio/env.stripped.c` (changes
   no byte that reaches the ROM; objcheck proves it), and drop the five
   `STRIPPED` lines.
4. **parameters.o is named as a file in the layout, not as a member.** In
   the SDK, os/parameters.s defines the boot-area globals (osTvType,
   osRomBase, osResetType, osMemSize, osAppNMIBuffer, ...) as absolute
   symbols, and osInitialize's references are what pull it out of the
   archive. Here those are assignments in hardcoded_syms.txt and our
   parameters.s is its 0x60 bytes of padding with no symbol, so ld does not
   load the member; the layout names
   `build/lib/libultra/src/os/parameters.s.o` instead. Fix: define those
   globals in parameters.s as the SDK does (absolute `.globl` symbols at
   0x80000300..), drop their lines from hardcoded_syms.txt, and name it as
   `build/lib/libultra_d.a:parameters.o` like its neighbours.
5. **Path mentions inside sources are stale** where a comment names a moved
   file (41 files under src/, lib/ and include/, e.g. `src/sn/libsn.c` in
   exception.s's header, `include/audiomgr.h` in sequencer.c); comments are
   source text, left for a later pass (`tools/refactor/apply_renames.py
   text` rewrites such mentions).
6. **libaudio inside libultra_d.a** follows the SDK and the ROM, against the
   task's first suggestion of a separate libaudio.a; one source list and one
   archive rule would split it out if a separate archive is wanted anyway.

