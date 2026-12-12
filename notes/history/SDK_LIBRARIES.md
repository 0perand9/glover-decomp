# How the original build organised the SDK code

Written while moving these objects into `src/libaudio`, `src/libultra/io` and
`src/libsprite`. The layout is a placeholder for a proper refactor; this file
records what is **evidence** and what is **inference**, so that refactor does
not have to re-derive it.

## Evidence: the filenames

Each SDK object calls the IRIX `assert()` macro, which bakes `__FILE__` into
`.rodata`. Eleven names are recoverable this way, in link order:

    env.c  reverb.c  save.c  synthesizer.c  sprite.c
    sprawdma.c  sirawread.c  sirawwrite.c  sirawdma.c  pirawread.c  epirawread.c

These are **bare filenames, not paths**. That is itself a fact about the
original build: `cc` was invoked with a bare filename (compiled from within
each source directory, or with `-o` and no path), so **the directory structure
cannot be recovered from `__FILE__`**. It also means our `#line 715 "sprite.c"`
directives are faithful — a path there would be wrong.

## Evidence: the grouping, from link order

Among carved objects the three groups form contiguous runs, with no
interleaving:

    0xCA300  libaudio/env            0xCD0D0  libsprite/sprite
    0xCB480  libaudio/reverb         0xCF790  libultra/io/sprawdma
    0xCC060  libaudio/save           0xD0410  libultra/io/sirawread
    0xCC310  libaudio/synthesizer    0xD04C0  libultra/io/sirawwrite
                                     0xD0710  libultra/io/sirawdma
                                     0xD13E0  libultra/io/pirawread

That is what a linker does when it pulls members out of an archive: a run per
archive, in the order the members were needed. Three runs, three archives.

Caveat: the gaps between runs contain **uncarved** objects, so the runs are
contiguous *among what is carved*. At least one uncarved object is plainly a
member of the run that follows it — `__osSpDeviceBusy` at vram `0x801CE730`
sits just before `sprawdma.c` and is `libultra/io` code. Expect the gaps to
fill in with members of the same archives rather than to falsify the grouping.

## Evidence: these objects were not built by the game's build

The libraries were assembled by a different assembler — no coprocessor-hazard
nops, real `sdc1`/`ldc1`, `li.s` expanded inline rather than pooled — with a
clean split at `0x801BB69C`/`0x801BF918` and no mixing. They also emit no
`$Revision:` rcsid pair, which the game's own sources all do. Both point the
same way: **these arrived as prebuilt objects, not as sources compiled
alongside Glover.**

## Inference: the archives

The N64 SDK shipped `libultra.a`, `libaudio.a` and a sprite library as
prebuilt archives; developers linked them. Everything above is consistent with
Glover having done exactly that, and nothing observed contradicts it.

**So the faithful end state is archives, not directories.** That is the target
for the refactor.

## Why we are not building archives yet

splat generates `linker_scripts/glover.ld` and names every object explicitly by
path, in ROM order:

    build/src/code_801425D0.c.o(.rodata);

To link real archives while preserving that ordering, the script would need
`libaudio.a:env.c.o(.rodata)` — which `ld` supports, but which means
post-processing or reconfiguring splat's output. The ROM is byte-identical
either way, so this buys fidelity of *process*, not of output. Deferred
deliberately.

## Inference: the directory names

`io/` for the raw-access files is well supported — the function names are
`__osSiRawReadIo`, `__osSiRawStartDma`, `__osSpRawStartDma`, `__osPiRawReadIo`,
which is libultra's `io/` in both the SDK's own tree and in other N64 decomp
projects. `libaudio` is supported by `alEnvmixer`/`alSave`/`alSynth`.
**`libsprite` is the weakest name here** — the object is `sprite.c` and its
entry point behaves like `spDraw`, but which archive it shipped in is not
established. Rename it freely.

## Next object

`epirawread.c` is the eleventh name and is **not yet carved**; its assert is at
vram `0x801D18A4` and its rodata run starts at `0x8010C710`. It belongs in
`src/libultra/io/`.
