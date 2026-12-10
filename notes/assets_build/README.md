# The asset region built from extracted files (2026-12-10)

Owner's instruction: "for the asset pack, it should pull it from the files. of
the dumped assets". README.md ("The asset region is built from files",
"Editing assets") is the user-facing description; HANDOFF.md ("The asset
region") the maintainer's. This file has the decisions and the measurements.

## Pipeline

```
baserom.z64 --gloverassets extract --no-views--> assets_dump/{manifest.json,rom_files/}
            --gloverassets pack --cache-------> build/assets.bin, build/assets_syms.ld
            --objcopy -I binary---------------> build/assets.o  (.data)
            --tools/asset_syms.py-------------> build/undefined_syms_auto.ld
            --ld, objcopy -O binary-----------> build/glover.z64
            --gloverassets checksum-----------> header CRCs recomputed in place
```

## Why an `o` segment and not a substituted `bin`

Two ways to stop linking splat's verbatim `assets/assets.bin`:

1. keep `type: bin` and give `build/assets/assets.bin.o` a Makefile rule
   that builds it from the pack instead of from `assets/assets.bin`;
2. make the segment `type: o`.

(2) is the one taken. splat's `o` segment exists for exactly this, a built
object it places but does not produce (`extract = False`): splat no longer
cuts 7.4 MB out of the ROM on every split, the generated linker script names
`build/assets.o(.data)`, a build product, and nothing in the tree is a file
with a name that says "from the ROM" while holding something else. The rest of
the generated script is unchanged (`assets_ROM_START` etc., the
`__romPos` arithmetic, `[0x800000]`), checked by diffing `glover.ld` before and
after: the one line differs. Under (1) the rule would have shadowed the
generic `build/%.bin.o` pattern rule for one file and splat would still write
the blob that is not used. `rsp/*` and `sn/exception` are `o` segments
already, so the mechanism is not new to the project.

A tree split before the change still has `assets/assets.bin`; the Makefile
leaves it out of `BIN_FILES`, so it is neither built nor linked.

## Addresses

splat writes every `D_B0xxxxxx` it saw referenced (144) into
`undefined_syms_auto.txt` as its original number. The pack defines 145 names
(`pack --syms`): one per file start (143) and the two records-block ends
(`D_B04D5890`, landscapes; `D_B077DE20`, input demos). All 144 of splat's are
among them; the one splat never saw is `D_B00F6680`, the debris at the head of
the region, which nothing references. `tools/asset_syms.py` copies
splat's file without them and fails if any linker script of the link assigns
a number inside the region, so each address is defined once, by the pack.
The two owner-ruled second names (`_B04D58A0SegmentRomEnd`,
`_B04E3EE0SegmentRomStart`, ruling of 2026-12-01) stay in
`hardcoded_syms.txt`, now as aliases of `D_B04DA9A0` / `D_B04E3EE0` rather
than numbers; `gloverassets` no longer carries them (`catalog.ALIASES` is
gone), so its `--syms` output is only the addresses.

ld cannot be told to prefer one script's assignment over another's in any way
that would be obvious to a reader, which is why the names are removed rather
than overridden.

## Shift test

`shift_test.sh SCRATCH [file] [bytes]` copies `rom_files/` to SCRATCH, appends
incompressible bytes to one file there, links the tree against the copy, and
runs `shiftcheck.py`, which reads every relocation against a symbol inside the
region out of a `--emit-relocs` copy of each link and checks, in the ROM, that
the address at each site moved exactly as far as its symbol, that nothing else
below the region changed, and scans for region addresses that are not
relocation sites. `assets_dump/` is not touched; the script relinks against it
at the end and checks the ROM is the original again (it is, both times).

The "asset symbols" count in the results is 147: the pack's 145 and the two
aliases in `hardcoded_syms.txt`.

| shift | symbols moved | reference sites | followed | unmoved, unchanged | other bytes changed |
|---|---|---|---|---|---|
| `texbanks/00_TITLE_TEX_BANK.bin` +64 KiB (`shift_result_texbank00_64k.txt`) | 145 of 147 | 282 | 281 of 281 | 1 | 0 |
| `landscapes/00_HUB1.lnd` +4100 B (`shift_result_landscape00_4100.txt`) | 69 of 147 | 282 | 131 of 131 | 151 | 0 |

The second moves the end of the landscape block (`D_B04D5890`, +0x1004) and
the start of the next file (`D_B04D58A0`, +0x1000, its alignment) by
different amounts; both followed.

**Raw references: none.** The scan's 24 candidates are all something else:

* `lui 0x1062` at ROM 0x0D4940 is `0x10624DD3`, the reciprocal for dividing
  by 1000 in `_Ldtob` (`libultra/libc/xldtob.c`);
* the 22 words at 0x0D6E50..0x0D6EA4 and the one at 0x0DF034 are pairs of
  entries of the `u16` tables `D_801D41D0` (`src/code_801D41D0.c`) and
  `D_801DDE20` (`src/code_801DDE20.c`).

A separate pass looked for every file boundary as a full 32-bit value in any
of the four spellings (ROM offset, 0x10000000 + offset, 0xB0000000 + offset,
0x90000000 + offset), as a `lui`+`addiu`/`ori` pair in `.text` and as a word
anywhere else below the region, outside the relocation sites: nothing.
Physical-address words (0x10xxxxxx) in data: eleven, all byte or halfword
patterns (`0x10101010`, more `u16` table entries, one word of RSP DMEM data).

## Boot test

mupen64plus 2.6.0 (glide64mk2, Xvfb), screenshots at frames 600, 1500, 2500
and 4000. A ROM with `xx_UNUSED_TEX_BANK` grown by 64 KiB (124 files moved:
object banks, landscapes, audio, songs, input demos) boots to the title
screen with the hub level loaded and rendered. Its frames differ from the
original ROM's, and so do those of a CONTROL ROM that is the original with one
unreferenced debris byte flipped and the checksum fixed: the shifted and the
control ROM are pixel-identical at all four frames. The difference from the
original is the emulator's per-game settings, which it finds by the ROM's
hash ("Glover (U) [!]" against "unknown rom"), not anything the move did.
Two runs of the original are pixel-identical, so the comparison is sound.

## Cost

* extraction, once: about 15 s without views (the build's: decompress, then
  the repack self-check), about 40 s with them;
* pack: about 10 s cold, 0.35 s with the cache warm; it runs on every make
  and replaces `build/assets.bin` only when the bytes change, so a no-op
  `make` relinks nothing;
* checksum: under a second, only when the ROM is relinked;
* an edit to one asset file: repack, objcopy, relink, checksum, about 3 s.
