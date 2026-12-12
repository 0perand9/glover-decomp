# Reference decompilations of the SDK, and what they say about Glover's version

Two public **matching** decompilations of the N64 SDK cover the library objects
in this ROM. Consult them before reverse-engineering any library function.

| project | covers | note |
|---|---|---|
| [`decompals/ultralib`](https://github.com/decompals/ultralib) | libultra **and libaudio and the sprite library**, SDK **2.0I–2.0L** + iQue 1.5 | version-specific `base/<ver>/` folders; builds `libultra.a`, **`libultra_d.a`** (debug) and `libultra_rom.a` |
| [`n64decomp/libreultra`](https://github.com/n64decomp/libreultra) | libultra | `src/io/` filenames match this ROM's exactly |

## Both are cloned on disk

    ../ultralib     (decompals/ultralib)
    ../libreultra   (n64decomp/libreultra)

Siblings of `glover/`, the same way `oldgcc/` holds the gcc 2.7.2.2 sources
this project already reads. **Reference material, not part of the build** —
nothing from them is tracked here, and nothing should be copied wholesale into
`src/`. Read them, diff against them, adapt from them.

`ultralib/base/{I,J,K,L}` holds four SDK versions, so you can see which files
exist in which version and which direction a refactor was moving.

## Glover linked a DEBUG build

Our library objects call `assert()`; ultralib's `libultra_d.a` target is exactly
that variant. Both reference decomps ship the NDEBUG sources, so **our asserts
are real and theirs are absent** — where the two disagree on assert presence,
we are right and nothing needs explaining.

This also means we hold information the reference decomps structurally cannot:
assert line numbers, and which arguments each function actually checks. For
example `pirawread.c` asserts only `data != NULL` and does **not** check that
`devAddr` is word-aligned, while both SI accessors do check their address. That
asymmetry is invisible under NDEBUG.

## How old Glover's SDK is — corrected

Two signals were recorded here and **both were wrong**. They are struck through
below so nobody rebuilds an argument on them.

1. ~~**`synthesizer.c` does not exist in ultralib 2.0I–2.0L**, so ours is the
   pre-split monolith of ~twenty `alSyn*` entry points.~~ **RETRACTED.**
   `ultralib/src/audio/synthesizer.c` does exist, alongside the nineteen
   `syn*.c` files, and it holds nine of our ten functions in our exact order.
   Ours is simply their `synthesizer.c`. The `syn*.c` files were never in it,
   and in this ROM they are a separate, still-uncarved object starting at
   0x801CB9B0 that already calls into ours through a global symbol.
2. ~~**`env.c` in ultralib still carries a header comment naming it
   `envmixer.c`**, so we are past a rename.~~ **RETRACTED.** That is SGI's own
   stale file header and is present in both references, so it dates nothing.

What actually survives, from `notes/history/LIBAUDIO.md`:

* **Assert line numbers, five of them, all agreeing.** ultralib carries
  explicit `#line` directives guarded by `BUILD_VERSION < VERSION_J` whose only
  purpose is to put particular asserts on particular lines for older builds.
  Ours land on exactly those lines in all five cases across three files. This
  is the strongest evidence available and only an assert-enabled build can see
  it — but note it places us at *or before* 2.0I, not strictly before, because
  2.0I shares that numbering.
* **Three file-split differences that do point earlier.** `alSynDelete` is
  still inside `synthesizer.c` here where 2.0I has `syndelete.c`; `_getRate`
  and `_getVol` are separate objects here where 2.0I has them as statics inside
  `env.c`. A fourth, `_timeToSamples` spelling its conversion out inline rather
  than calling `_timeToSamplesNoRound`, points the same way.
* **One counter-indication.** The `$Revision:` pair this ROM carries, 1.17 and
  1.49, is the same pair ultralib's `env.c` and `reverb.c` carry as `#ident`
  lines, which suggests the same vintage rather than an older one.

**So the version is not established.** Do not let a version assumption drive a
decompilation decision: where the ROM differs from the reference, record the
difference and follow the ROM.

### Two notes on reading the `$Revision:` numbers

RCS revisions are **per file with independent lineages**, so ultralib's
`sp.h` at 1.16 (dated 1998/04/17) sitting beside `gu.h` at 1.48 (1999/07/13) is
just a header that stopped changing — those numbers *are* comparable. What is
not established is the **mapping**: `1.17` is not `sp.h`. It appears in 42
`io` files, 9 `audio`, 5 `rg`, 1 `sp` and 1 `sched`, and a file carrying it
includes only `os_internal.h` and `piint.h`, so it is a broadly-included
internal header. `1.49` is likewise spread across `audio/` and `gu/`.

And the reason the counter-indication above carries weight: **ultralib's
checked-in headers carry neither 1.17 nor 1.49 anywhere** — its snapshot is
`os_internal.h` 1.20, `os.h` 1.168, `ultratypes.h` 1.6, `libaudio.h` 1.173,
`sp.h` 1.16, `gu.h` 1.48. So it checked in a *later* header snapshot than the
objects it decompiled, and 1.17/1.49 survive there only as `#ident` lines
transcribed out of those objects. Our ROM carrying the same pair is therefore a
direct match against the build ultralib decompiled, not against its headers.


### And a counter-indication

The `$Revision:` pair this ROM carries — **1.17 and 1.49**, 55 times each and
always together — is **the same pair `ultralib/src/audio/env.c` and `reverb.c`
carry** as `#ident` lines. Those are header-derived idents, which is why they
repeat: every source file including those two headers emits both. That points
to Glover's headers being the *same vintage* as the objects ultralib
decompiled, not older.

I first wrote that comparing ultralib's checked-in `sp.h` (1.16, 1998/04/17)
and `gu.h` (1.48, 1999/07/13) against our 1.17/1.49 was "not meaningful". That
was wrong-headed — RCS revisions are **per file with independent lineages**, so
`sp.h` sitting at 1.16 from April 1998 while `gu.h` is at 1.48 from July 1999
is exactly what you expect from a header that simply stopped changing. Those
numbers *are* comparable.

What is wrong is the **mapping** I guessed. `1.17` is not `sp.h`: it appears in
42 `io` files, 9 `audio`, 5 `rg`, 1 `sp` and 1 `sched`, and a file carrying it
(`io/pigetstat.c`) includes only `PR/os_internal.h` and `PRinternal/piint.h`.
A header included across `io`, `audio`, `rg` and `sched` is a broadly-included
internal header, not the sprite header. `1.49` is likewise spread across
`audio/` and `gu/`. **Which headers they are is not established.**

The decisive observation is elsewhere: **ultralib's checked-in headers carry
neither 1.17 nor 1.49 anywhere** — its snapshot is `os_internal.h` 1.20,
`os.h` 1.168, `ultratypes.h` 1.6, `libaudio.h` 1.173, `sp.h` 1.16, `gu.h` 1.48.
So ultralib checked in a *later* header snapshot than the objects it
decompiled were built against, and the only place 1.17/1.49 survive there is as
`#ident` lines transcribed **from those objects**. Our ROM carries the same
pair. That is a direct same-vintage match between Glover's build and the build
ultralib decompiled, and it is the strongest version evidence available.

### What the microcode says (2026-12-09)

The ROM carries one SDK release string: **"RSP SW Version: 2.0H, 02-12-97"**,
at 0x801F30B0, inside the DMEM data of the Sprite2D microcode
(`notes/MICROCODE.md`), with the "SGI U64 GFX SW TEAM" credit after it. That
is strong evidence that **the SGI microcode objects linked into Glover come
from the 2.0H release** (dated 12 February 1997).

It is **not** proof of the libultra version. The microcode objects are
separate files that a developer links by name, and they need not come from
the same release as `libultra_d.a`; the graphics microcode beside it is
Nintendo's F3DEX 1.21, which was not part of the SGI release at all. What it
does is fit the other signals: the assert line numbers place the libraries
at or before 2.0I, and the three file-split differences point earlier than
2.0I. A 2.0H microcode set beside an at-or-before-2.0I libultra is
consistent; it does not establish that the libultra is 2.0H.

### What the cartridge header says (2026-12-10)

The header's release word at ROM 0x0C is **0x00001444** (`src/header.s`).
It is commonly read as a libultra release, "20" + 'D' = **2.0D**. Like the
microcode string it is a signal, not proof, and a weaker one: the word comes
from the header template the SDK's ROM tool writes, not from any object of
the linked libraries, so at most it dates that tool. Set beside the
microcode's 2.0H it says only that the build environment was a 2.0-series
SDK; it does not decide the libultra version either way.

### Where that leaves it

**Glover's SDK version is not established.** One structural signal says older
than the reference; the ident pair says same vintage; the microcode is 2.0H
(above), which says nothing firm about libultra. Treat any version claim
as open, and **do not let a version assumption drive a decompilation decision**
— use the ROM.

### Why you cannot date it from the revisions alone

There are exactly **two** distinct `$Revision:` values in the whole ROM. They
are header idents, not per-file revisions, so there is no "latest" to take and
no per-file value to compare against a reference file's. They are still a
useful *fingerprint* — matching the pair against a reference's transcribed
idents is a real test, and it is the one performed above.

**Practical consequence, and it does not depend on resolving the version:**
treat both references as a guide to *structure and names*, not as source to
copy. Where a reference disagrees with this ROM, **the ROM wins**, and the
disagreement is a fact to record beside the carve. It is **not** evidence for a
version theory, and not a reason to prefer one reference over the other.

**A reference file whose function set exactly matches an unpadded run in this
ROM is strong corroboration of both the grouping and the name.**
`os/timerintr.c` (four functions), `audio/drvrnew.c` (eight) and
`libc/string.c` (three) each landed that way. `ultralib/src/` is organised by
subsystem — `io/`, `os/`, `libc/`, `gu/`, `audio/`, `sp/`, `sched/`, `gt/`,
`rg/` — which tells you what kinds of object to expect in the library region
and how they group. See `SDK_REGION_MAP.md`.


## The sprite library is `sp`, not `libsprite`

`ultralib/src/sp/sprite.c` defines `spInit`, `spDraw`, `spFinish`, `spMove`,
`spScissor`, `spSetZ` and `drawbitmap` — seven functions against our eight.
Our `src/libsprite/` should become `src/sp/`, which is the SDK's own directory
name and resolves the one grouping I had flagged as weakest.

## Scale of what is left

The library region `0x801BB6A0`–`0x801D4200` was described here as **354
functions still in raw assembly**. About **60 of those are not functions at
all**: 0x801BC710–0x801BF880 is RSP microcode living in `.text`, which the
splitter disassembles as MIPS. See `SDK_REGION_MAP.md`, which maps the region
object by object and says how each identification was made. (Corrected
2026-12-09: the microcode is 0x801BC710–0x801BF800, three microcodes, now
built from armips source; `notes/MICROCODE.md`. From 0x801BF800 it is IDO
CPU code, `notes/FUNCTION_REGIONS.md`.)

Only 11 objects assert, so the assert-name oracle is exhausted — everything
further has to be identified by matching behaviour against these reference
decompilations.
