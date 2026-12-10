# include/

The game's headers. The libraries' headers are with the libraries
(notes/LIBRARIES.md): each library has a public `lib/<name>/include/`, which
the game compiles against, and keeps its private headers beside its sources,
which the game cannot reach.

| header | what |
|---|---|
| `types.h` | `typedef struct Tag Name;` for every game record, ahead of its definition |
| `<module>.h` | one per game source file that others use: `actor.h` for `src/game/actor.c`, ... |
| `assets.h` | the asset pack's symbols (`D_B0xxxxxx`: build/assets_syms.ld defines them) |

What the game also sees, from the libraries' public directories:

| directory | headers |
|---|---|
| `lib/libultra/include/` | `common.h` (the scalar typedefs s8 .. u64, f32, f64, NULL; the PR headers include it), `PR/` (the SDK's public headers), `assert.h`, `stdarg.h`, `stddef.h`, `stdlib.h`, `string.h` (the libc the SDK sources were built against) |
| `lib/libsn/include/` | `libsn.h` (SN's PC file server and debugger entry points) |
| `lib/audiodrv/include/` | `sequencer.h` (the IDO audio driver's interface to the game) |

The audio driver's `synth.h` and `audiomgr.h` are private to it
(`lib/audiodrv/src/`); libultra's `osint.h`, `piint.h`, `synthInternals.h`
and the rest are private to libultra (`lib/libultra/src/`). The assembler's
macros, `macro.inc`, are part of the toolchain: `tools/asm/`.

Until 2026-12-10 the game's shared declarations were three files,
`structs.h` (types), `functions.h` (prototypes) and `variables.h` (globals).
They were split by `tools/refactor/split_headers.py`, which moved every
declaration verbatim with its comment; `notes/REFACTOR_PLAN.md` has the
measurements behind the rules below.

## What a module header holds

In this order: its includes; the records its module owns
(`tools/refactor/types.tsv` says which module owns which record: the one
that makes or keeps it, not the one that mentions it most); the prototypes
of the functions its file defines that other files call; the globals its
object defines that other files use.

A record is defined as `struct Tag { ... };` and its typedef is in
`types.h`, because this cc1 rejects a repeated typedef. So a header names
another module's record by pointer without including it, and includes
another module header only for a record it embeds by value. The include
graph has no cycle; `split_headers.py` refuses one.

A game file includes `common.h`, `types.h`, the `PR/` headers whose names it
uses, and the module headers whose declarations it uses, including every
header that defines a record reachable through the pointers of those (code
reaches members whose type it never names). `tools/refactor/include_files.py`
computes the set.

## Rules (each was a rule of the old headers, and still holds)

- **A declaration is in a header when more than one game file uses it**, and
  every one of those files is byte-identical with it (`make objcheck`).
- **The prototype is the definition's own first line, on ONE line**:
  `tools/asm_processor.py` takes a wrapped prototype for a definition.
- **A prototype a caller must not see** is wrapped in
  `#ifndef LOCAL_PROTOTYPE_<name>`; that caller defines the macro and keeps
  its own declaration, marked PROTOTYPE EXCEPTION with the measurement
  (`notes/reconcile/EXCEPTIONS.md`). **`platCarry` is in no header at all**:
  its call in actor.c, above its definition in the same file, is byte-exact
  only unprototyped (the u8 argument goes over unnarrowed;
  notes/REFACTOR_PLAN.md).
- **Member or global of its own.** An address inside an object is declared as
  that object's member, never as a symbol of its own: the two compile
  differently under this cc1, so the spelling is a claim the ROM can test.
  Where a file is byte-exact only with the free-standing spelling it keeps
  its own declaration, marked FREE-STANDING EXCEPTION, listed in
  `notes/reconcile/EXCEPTIONS.md`.
- **Spellings are kept as they are**, `float` against `f32` included: under
  this cc1 `extern float x` and `extern f32 x` can compile differently
  (main.c's `D_801EC7F8`).

## The .bss rule

A file that DEFINES its uninitialised globals (the Makefile's
`COMM_IN_ORDER := 1` lines) gets them placed in .bss in the order it FIRST
DECLARES them, headers included: cc1 writes the `.comm` lines in
first-declaration order and the link keeps it (notes/STITCH_FREE.md, "What a
header may and may not do"). So:

- a defining file's uninitialised globals are declared in **its own module
  header, all of them or none, as one run in the order the file defines
  them**, and in no other header;
- where the file's .bss block holds statics (levplat.c, levelcode.c), the
  file includes its own header **below** the block, and nothing it includes
  above the block may include that header (game.c does the same);
- initialised globals are not affected: .data follows the definition.

`python notes/reconcile/var.py check` (on a built tree) verifies both halves:
all-or-none in one header in definition order, and, in each defining file's
preprocessed text, first declarations in definition order. It lists every
defining file with its state. `var.py bss FILE` declares a file's whole run
in its header in one step; `var.py land NAME` moves one global's declaration
into the header of the object that defines it.
