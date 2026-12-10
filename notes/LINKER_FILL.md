# Linker fill, debris and the zero run (2026-12-10)

What sits between objects in the main segment, and how the build makes it.
Until this change it was ~225 splat blobs (`pad_*`, `main_seam_*`, `main1*`,
`main2*`, `main_rdata*`, `main_data_r*`, eight odd-sized `bin`s and three
`pad` subsegments) emitted from `asm/` and `assets/`. Now it is one rule and
one file.

**Update (later on 2026-12-10).** The link is now the hand-kept
`linker_scripts/rom.ld`, not splat's script rewritten by `link_fill.py`: the
`. = ALIGN(16);` statements and the debris placements described below are
written in that file, and `link_fill.py` only keeps `--check` (which also
checks `src/bss_unowned.s`, the `.bss` ranges no C defines yet). Where this
note says link_fill "rewrites" or "places", read "the layout has". The rule
and the measurements are unchanged.

## The rule

Every input section of every object in `.main` -- C, SN, microcode,
libultra `.s`, at all three of `.rodata`, `.text`, `.data` -- starts on a
16-byte boundary. Measured on the linked map before the change: of all input
sections not cut as a gap blob, none starts off the line. (The only ones that
did were the eight `bin` gap pieces.) That is the "object starts are
16-aligned" oracle of HANDOFF.md, now for every section of every object.

So the original linker aligned each object to 16 and the gap held whatever
was in its buffer: zeros, or debris. The build does the same:

* `tools/link_fill.py` rewrites splat's `linker_scripts/glover.ld` into
  `build/glover.ld` (Makefile), with `. = ALIGN(16);` in front of every
  input statement of `.main`'s loaded part. `.main_bss` is not touched (its
  statics are 8/4/2-aligned, notes/BSS_ALIGNMENT.md). The output section's
  `FILL(0)` makes the alignment zeros.
* The non-zero contents come from `src/sn/linker_debris.s`, one section per
  piece named `.<kind>.<vram>`. link_fill places each piece directly behind
  the input statement of the object it follows -- the glover.yaml subsegment
  it lies in -- so it starts where that object ends and the next ALIGN pads
  any zeros after it. A gap that is zeros then debris starts its piece at the
  gap start; debris then zeros ends it at the last non-zero byte. That is how
  the rule and the table compose; no gap needs anything else.
* `link_fill.py --check build/glover.map` runs after every link and fails it
  if a piece is missing or not at the address in its name.

Why not the alternatives:

* `SUBALIGN(16)` on `.main` (splat's `subalign`): it would also force each
  debris piece, which must start off the line, onto it, and splat writes the
  same SUBALIGN for `.main_bss`.
* `--pad-text16` in fixup_asm (like `--pad-rodata16`/`--pad-data16`): per
  object, so a flag on ~150 TUs, and it cannot make debris. The existing
  `--pad-*16` flags still work and are now redundant with the rule (a zero
  tail to the line is what the ALIGN makes anyway); they were left alone.
* Gap subsegments of a new splat type: one yaml entry per gap again.

### What happened to the yaml

Gap subsegments are gone. Where the subsegment in front of a gap is one
splat extracts by extent (here only libultra `.s` objects followed by zero
pads, twelve of them), a one-element end marker `- [0x...]` stops it at the
gap, so the `.s` does not grow. Everywhere else the previous `c`/`.rodata`/
`.data`/`o` subsegment simply runs over the gap in splat's view; that only
changes what splat writes to `asm/nonmatchings` (unused: there are no
pragmas). Older yaml comments that name a removed blob describe where its
bytes used to be cut; the note at `subalign: 1` says so.

## Counts

| | pieces | bytes |
|---|---|---|
| gaps between objects (excluding the zero run) | 224 | |
| ... all zeros: the ALIGN alone | 109 | |
| ... with non-zero content: pieces in the file, ALIGN after them | 115 | |
| alignment zeros (map `*fill*` lines in `.main`) | | 957 |
| `.debris.*` | 114 | 959 |
| `.unowned.*` | 3 | 1,992 |
| `.objdata.*` | 7 | 16 |

The old blobs were 109 all-zero pieces, ~94 non-zero, 17 mixed, 8 bins and
3 `pad` subsegments; several gaps were cut in two or three blobs.

`tools/progress.py` now counts every byte of `.header` + `.entry` + `.main`:
1,005,248, which is 88 more than before -- the eight `bin`s (81 B, which it
used to report as "raw blobs" next to the boot code) and the three `pad`
subsegments (7 B, which emitted no input section and so were in no bucket).
The strict figure moved from 97.18% to 97.17% for that reason only.

## The three kinds of piece

* **`.debris.*`** -- the linker's buffer contents. Text fragments of its
  MSVC C++ runtime ("?uflow@?$basic_streambuf", "V?$allocator",
  "flags@@YA?AU", "har_traits@G"), PE import-table pieces ("__imp_",
  ".idata$4", ".idata$5", "D.dll/"), C runtime names ("_tcspbrk",
  "__p__winminor"), its version banner ("INK 4.20"), and binary record-like
  words (the "seam records" of notes/TU_MAP.md). No input object contains
  them and no option produces them; the file is a copy. Each piece's comment
  says where it is, what it reads as, and any evidence from the old yaml
  comment (e.g. why a word cannot be an instruction).
* **`.objdata.*`** -- NOT debris. Seven variables whose object's `.c` declares
  them `extern` because they end off a word boundary and the old `data`
  fillers could only start on one: code_80162BE0's two u8 at 0x801EEBC8,
  code_801802E0's u8 at 0x801EFCA0 (its whole `.data`), code_80182090's s16
  at 0x801EFD44, code_8018B310's s16 at 0x801EFDB8, code_8019A990's s16[3]
  at 0x801F0228, code_801A6820's two u8 at 0x801F0278, code_801B7B40's u8 at
  0x801F2180. The pieces define the symbols the C uses. **That limit is gone
  now**: a piece may start on any byte, so each variable can be defined in
  its `.c` and its piece deleted (the debris behind it stays a piece). Not
  done here, because the src/*.c files are being renamed in parallel; it is
  counted as remaining work.
* **`.unowned.*`** -- the documented unowned items, placed by the same
  mechanism because they sit in gaps: the word 0x0000003C at 0x801E65BC
  (owner ruling 2026-12-09: the evidence does not decide), the unreferenced
  0.008f at 0x801F1A88 (probably code_801A8E30's last variable, not claimed,
  notes/DATA_HIGH_EXTENTS.md), and the zero run below.

## The zero run, 0x801F3640..0x801F3E00 (1,984 bytes)

Between gspSprite2D's DMEM data (0x801F2E40, 0x800) and aspMain's
(0x801F3E00). Asked: is it part of a microcode's data image?

What is established:

* **Not alignment.** 0x7C0 bytes; the rule leaves at most 15, and no other
  gap in the ROM is over 20.
* **Not aspMain's.** The audio task's `ucode_data` is 0x801F3E00
  (code_801C2C10.c), so its image starts there; nothing points lower.
* **0x800 + 0x7C0 = 0xFC0**, exactly the DMEM below the OSTask, which rspboot
  loads at DMEM 0xFC0 (gspSprite2D reads it at 0xFC4). A Sprite2D image of
  0xFC0 bytes would fill DMEM up to the task. That is the one fact for the
  microcode reading, and it is only a size coincidence.
* **The task's `ucode_data_size` says nothing either way.** Every gfx task
  passes 0x800 (code_80139D70.c), but so does the audio task
  (code_801C2C10.c) while aspMain's image is 0x2C0: the field is the SDK's
  fixed SP_UCODE_DATA_SIZE, not an image size, so it neither bounds
  Sprite2D's image at 0x800 nor shows it longer.

Against the microcode reading:

* **The sister image is 0x800.** gspF3DEX_fifo's data ends at exactly 0x800,
  flush against gspSprite2D's, although F3DEX's code uses DMEM up to 0xC46
  and 0xFC4..0xFF0 as well. So an F3D-family data image in this link is the
  fixed 0x800, not "DMEM up to the task".
* **Sprite2D's own image already pads to 0x800.** Its last non-zero byte is at
  DMEM 0x335; 0x336..0x800 is zeros. That is a padded 0x800 image, as
  F3DEX's (last non-zero 0x397) is.
* **Sprite2D's code does not use what an 0xFC0 image would add.** The DMEM
  addresses it names above 0x800 are 0x8E4..0x8F0, the output buffer from
  0x9E0, and 0xDE0..0xDF2; above that only the task at 0xFC4. An image
  carrying its reserved workspace would end near 0xE00, not 0xFC0.
* Neither end has debris, but neither end needs padding (both 16-aligned), so
  that is no evidence.

Other readings: a text-less object with 0x7C0 bytes of zero-initialised
`.data` (no text lies between Sprite2D's and aspMain's, so it would have
none; nothing references it). Possible, unshown.

**Verdict: unowned, as ruled on 2026-12-09.** The evidence does not place it
in a microcode's data image; the one fact for it is a size coincidence, and
the sister image argues against. It is `.unowned.801F3640` (`.fill 0x7C0`)
in src/sn/linker_debris.s rather than a splat blob, and progress.py counts it
with the linker output (it is not work). What would decide it: the data size
of gspSprite2D in another ROM that links it, or of the SDK's `gspSprite2D.o`
(not consulted; proprietary). If either shows 0xFC0, move the `.fill` into
src/rsp/gspSprite2D.s's data image and delete the piece.

## What is still emitted from asm/ in the code segment

After this change, from the linker map:

* original assembly: `asm/entry.s` and `asm/libultra/**` (with
  `asm/data/libultra/**`), as before;
* `asm/header.s`, the 64-byte ROM header (written by the image tool, not the
  linker). It is the only non-C byte of the code segment that is neither
  original assembly nor linker output nor a documented unowned item;
  progress.py counts it as remaining work. It could be a tracked source
  like the microcode;
* `asm/data/main_bss*.bss.s` -- the .bss filler chain; NOLOAD, no ROM bytes.

Nothing else.
