# Reference decompilations of the SDK, and what they say about Glover's version

Two public **matching** decompilations of the N64 SDK cover the library objects
in this ROM. Consult them before reverse-engineering any library function.

| project | covers | note |
|---|---|---|
| [`decompals/ultralib`](https://github.com/decompals/ultralib) | libultra **and libaudio and the sprite library**, SDK **2.0I–2.0L** + iQue 1.5 | version-specific `base/<ver>/` folders; builds `libultra.a`, **`libultra_d.a`** (debug) and `libultra_rom.a` |
| [`n64decomp/libreultra`](https://github.com/n64decomp/libreultra) | libultra | `src/io/` filenames match this ROM's exactly |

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

## The SDK version is NOT established

An earlier version of this file claimed Glover's SDK predates 2.0I on three
independent signals. **Two of the three were wrong**, and were built on a
web-fetched summary of a directory listing rather than on the files. With both
references cloned locally they collapse:

- *"`synthesizer.c` does not exist in 2.0I, so ours is a pre-split monolith."*
  **False.** `synthesizer.c` exists in both references, alongside the 19
  one-function `syn*.c` files. It is an ordinary file, not something we have
  and they lack.
- *"ultralib's `env.c` carries a header comment naming it `envmixer.c`, so we
  are past a rename."* **Not a signal.** That comment is SGI's own stale file
  header and appears in both references. It says nothing about our version.

**One structural signal survives, and it was verified by reading the function
list rather than a summary:** `ultralib/src/sp/sprite.c` defines `spSetZ`,
`spMove`, `spScissor`, `drawbitmap`, `spInit`, `spDraw` and `spFinish`, and
**not** `spSetAttribute`, which it keeps in its own `setattribute.c`. Ours has
`spSetAttribute` inside `sprite.c`. That points older.

**And there is a counter-indication.** The `$Revision:` pair this ROM carries —
1.17 and 1.49, 55 times and always together — is the same pair that
`ultralib/src/audio/env.c` and `reverb.c` carry as `#ident` lines. They are
header-derived idents, which is why they repeat across 55 files, and they point
at the same vintage as the objects ultralib decompiled rather than an older
one.

Do **not** compare against ultralib's checked-in `include/PR/sp.h` (1.16) or
`gu.h` (1.48) and conclude ours are one newer. Those are ultralib's own later
header copies, a different artifact from the idents baked into the objects.

**Practical consequence, unchanged in substance:** treat both references as a
guide to *structure and names*, not as source to copy. Where a reference
disagrees with this ROM, the ROM wins, and the disagreement is a fact to record
beside the carve. It is **not** evidence for a version theory, and it is not a
reason to prefer one reference over the other.

## The references are cloned locally

    ../ultralib     (decompals/ultralib)
    ../libreultra   (n64decomp/libreultra)

Siblings of `glover/`, the same way `oldgcc/` is. Reference material, not part
of the build: nothing from them is committed here and nothing is copied
wholesale into `src/`.

`ultralib/src/` is organised by subsystem — `io/`, `os/`, `libc/`, `gu/`,
`audio/`, `sp/`, `sched/`, `gt/`, `rg/` — which is directly useful for the
library region: it says what *kinds* of object to expect and how they group.
A reference file that holds exactly the set of functions an unpadded run in
this ROM contains is strong corroboration of both the grouping and the name;
`os/timerintr.c` (four functions), `audio/drvrnew.c` (eight) and
`libc/string.c` (three) each landed that way. See `SDK_REGION_MAP.md`.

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
object by object and says how each identification was made.

Only 11 objects assert, so the assert-name oracle is exhausted — everything
further has to be identified by matching behaviour against these reference
decompilations.
