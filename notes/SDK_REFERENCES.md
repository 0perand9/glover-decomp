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

## Glover's SDK is OLDER than 2.0I

**Three** independent signals. The first two are filenames this ROM gives us
directly via its assert strings; the third is an object layout:

1. **`synthesizer.c` does not exist in ultralib 2.0I–2.0L.** That version has
   the synthesizer split across many one-function files — `synaddplayer.c`,
   `synallocvoice.c`, `synfreefx.c`, `syngetfxref.c`, `synsetfxparam.c`, and
   about twenty more. Our ROM has a single `synthesizer.c` containing ten
   functions, i.e. **the pre-split monolith**.
2. **`env.c` in ultralib still carries a header comment naming it
   `envmixer.c`**, the name it had before a rename. Ours is `env.c`, so we are
   after that rename and before the synthesizer split.

3. **The sprite library is mid-refactor.** `spSetAttribute` is still the first
   function inside our `sprite.c`, with no pad between it and `spSetZ` — by
   2.0I it has moved out to its own `setattribute.c`. But the *rest* of that
   same split has already happened here: `spColor` (`0x801CC010`),
   `spClearAttribute` (`0x801CC030`) and `spScale` (`0x801CC050`) are three
   separate one-function objects, each padded to its own 16-byte boundary,
   exactly as ultralib's `color.c` / `clearattribute.c` / `spscale.c`. So
   Glover sits **between two waves of the same refactor**, which brackets the
   version more tightly than either filename signal alone.

`reverb.c`, `save.c` and `env.c` do exist under those exact names in 2.0I, so
those three can be read against ultralib directly.

**Practical consequence:** treat ultralib as a guide to *structure and names*,
not as a source to copy. Where it disagrees with this ROM, the ROM wins and the
difference is a fact about Glover's SDK version worth recording.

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
