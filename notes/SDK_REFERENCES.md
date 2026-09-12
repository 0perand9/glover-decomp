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

What actually survives, from `notes/LIBAUDIO.md`:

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
