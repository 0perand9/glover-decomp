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

## Dating Glover's SDK — RETRACTED, and what actually stands

**I previously asserted here that Glover's SDK predates 2.0I on three
independent signals. Two of those were wrong.** They were built on a web-fetched
summary of a directory listing rather than on the files, and both collapse once
the references are read locally.

| signal | verdict |
|---|---|
| `synthesizer.c` absent from 2.0I, so ours is a pre-split monolith | **FALSE.** `synthesizer.c` exists in *both* references, alongside 19 `syn*.c` files. It is a real file, not a monolith we have and they lack. |
| ultralib's `env.c` carries a header comment naming it `envmixer.c`, so we are past a rename | **NOT A SIGNAL.** That comment is SGI's own stale file header and is present in both references. It says nothing about our version. |
| `spSetAttribute` inside our `sprite.c`, split out to `setattribute.c` in the reference | **STANDS.** Verified by reading the reference's function list: `src/sp/sprite.c` defines `spSetZ`, `spMove`, `spScissor`, `drawbitmap`, `spInit`, `spDraw`, `spFinish` and **not** `spSetAttribute`, which lives in `setattribute.c`. |

### And a counter-indication

The `$Revision:` pair this ROM carries — **1.17 and 1.49**, 55 times each and
always together — is **the same pair `ultralib/src/audio/env.c` and `reverb.c`
carry** as `#ident` lines. Those are header-derived idents, which is why they
repeat: every source file including those two headers emits both. That points
to Glover's headers being the *same vintage* as the objects ultralib
decompiled, not older.

Do **not** read ultralib's checked-in `include/PR/sp.h` (1.16, dated
1998/04/17) and `gu.h` (1.48, 1999/07/13) as "one older than ours". Those are
ultralib's own later header copies, a different artifact from the idents baked
into the objects. Comparing across the two is not meaningful.

### Where that leaves it

**Glover's SDK version is not established.** One structural signal says older
than the reference; the ident pair says same vintage. Treat any version claim
as open, and **do not let a version assumption drive a decompilation decision**
— use the ROM.

### Why you cannot date it from the revisions alone

There are exactly **two** distinct `$Revision:` values in the whole ROM. They
are header idents, not per-file revisions, so there is no "latest" to take and
no per-file value to compare against a reference file's. They are still a
useful *fingerprint* — matching the pair against a reference's transcribed
idents is a real test, and it is the one performed above.

## The sprite library is `sp`, not `libsprite`

`ultralib/src/sp/sprite.c` defines `spInit`, `spDraw`, `spFinish`, `spMove`,
`spScissor`, `spSetZ` and `drawbitmap` — seven functions against our eight.
Our `src/libsprite/` should become `src/sp/`, which is the SDK's own directory
name and resolves the one grouping I had flagged as weakest.

## Scale of what is left

The library region `0x801BB6A0`–`0x801D4200` holds **354 functions still in raw
assembly** against 16 carved into TUs. Only 11 objects assert, so the
assert-name oracle is exhausted — everything further has to be identified by
matching behaviour against these reference decompilations.
