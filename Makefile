# Glover (USA) matching decompilation
#
# Primary targets:
#   make           - build build/glover.z64 from the tracked source, the layout
#                    linker_scripts/rom.ld, and two things extracted once from
#                    baserom.z64 (on the first make): the asset files
#                    (assets_dump/) and the IPL3 boot code (boot_dump/)
#   make split     - disassemble baserom.z64 into asm/ (a development aid for
#                    reading and matching code; the build does not use it)
#   make verify    - build, then prove the result is byte-identical to baserom.z64
#   make progress  - report how much of the ROM is decompiled to C
#   make clean     - remove build output
#   make distclean - also remove split output (never assets_dump/ or boot_dump/:
#                    they are what the ROM is built from, and may hold edits)

BASENAME  := glover
BASEROM   := baserom.z64
TARGET    := build/$(BASENAME).z64
ELF       := build/$(BASENAME).elf
MAP       := build/$(BASENAME).map
# The layout of the whole cartridge, hand-maintained: every segment and every
# object's sections in ROM order, with the original linker's gap rule written
# out (notes/LINKER_FILL.md). It is also the list of what is linked: ld opens
# each file it names, and O_FILES below is read from it.
LDSCRIPT  := linker_scripts/rom.ld
LINKER_DEBRIS   := src/sn/linker_debris.s
# The .bss ranges the C does not define yet, one section per range, placed by
# the layout like the debris and checked the same way.
UNOWNED_BSS     := src/bss_unowned.s
BASEROM_SHA1 := 270be17b3c8da9b88a7b99c2a545b0bce16837f4

# Toolchain. Override CROSS= if you have your own mips binutils on PATH.
CROSS   ?= mips-unknown-linux-gnu-
AS      := $(CROSS)as
LD      := $(CROSS)ld
OBJCOPY := $(CROSS)objcopy
OBJDUMP := $(CROSS)objdump
NM      := $(CROSS)nm
AR      := $(CROSS)ar

# The build needs only the standard library (the nix shell's python3 will
# do); the development tools want the venv beside the checkout (splat etc.).
PYTHON  ?= $(if $(wildcard ../.venv/bin/python),../.venv/bin/python,python3)

# Period compiler. GCC 2.7.2.3 (1997) is what actually built this game; modern
# GCC does not come close. Only cc1 is needed -- it emits .s and binutils takes
# it from there.
# Default compiler: stock GCC 2.7.2.3, built from source (tools/gcc272/README.md).
#
# The real compiler is SN Systems 2.7.2 build 0001 -- Glover is a UK title and SN
# was the UK vendor toolchain. It reproduces every function stock 2.7.2 does plus
# ones stock cannot (see the per-file override below). It is NOT the default only
# because it is a Windows binary and its -O2 path cannot create its temp file
# under Wine: it exits 0 having emitted just a .file directive and no code. That
# is a limitation of running it here, not evidence the game used two compilers.
# Note SN build 0006 is not equivalent to 0001 and matches strictly worse.
CC1      := tools/sn272/cc1-sn0001
# Default optimisation level. Glover was NOT built with a single global -O
# level, so this is only a default -- see the per-file overrides below.
CC1FLAGS ?= -O2 -quiet
# cc1 is the compiler proper and expects preprocessed input -- it segfaults on a
# comment, because in the real pipeline cpp strips those first. Preprocessing is
# purely textual so a modern cpp is fine here; it cannot affect codegen.
CPP      ?= cpp
CPPFLAGS ?= -nostdinc
# Where an object's headers come from: the game's include/ by default; each
# library's Makefile sets its own (its public include/, the public include/
# of any library it uses) for its objects. A quoted include also resolves
# beside the source (-I$(dir $<) in the rule), which is where a library's
# private headers are.
INCLUDES := -Iinclude -I.

# -mabi=32 -march=vr4300: the N64's CPU. -no-pad-sections keeps the assembler
# from inserting alignment padding we did not ask for, which would break matching.
# -no-pad-sections is load-bearing for matching: without it the assembler rounds
# each section's size up to its alignment. Glover's .text ends at 0x801D41CC and
# .rodata at 0x801F5680, neither of which is 16-aligned, so the padding adds 4
# bytes to each and shifts everything downstream.
# The assembler's -O level must MATCH the compiler's, per file:
#
#   cc1 -O2  ->  as -O2   optimised code leaves its delay slots for the
#                         assembler to fill, so branches must be swapped.
#   cc1 -O0  ->  as -O1   unoptimised code has unfilled delay slots in the ROM,
#                         so branches must NOT be swapped; -O1 additionally
#                         drops the mult/mflo hazard nops GNU as inserts but the
#                         period assembler did not.
#
# Getting this wrong is silent: a mismatched level changes a function's length
# and shifts the whole ROM. It also hid for a long time, because editing the
# Makefile does not invalidate existing objects -- a stale, correctly-built .o
# kept the ROM matching until the next clean build.
#
# -O0 = do not remove unneeded NOPs, do not swap branches. Required for the
# splat-generated asm, whose nops are the ROM's own bytes and must survive
# verbatim. (Their .set noreorder is NOT sufficient -- -O1 still strips nops
# inside those regions, which shifts main_after.s and breaks the match.)
#
# -O1 = remove unneeded NOPs but do NOT swap branches. Required for C-derived
# asm, and both halves matter:
#   * not swapping branches keeps the assembler from hoisting real instructions
#     into delay slots. cc1 emits no .set directives and no nops at -O0, leaving
#     slot scheduling to the assembler, and the original only ever used nops.
#   * removing unneeded NOPs drops the mult/mflo hazard nops GNU as inserts.
#     The period assembler did not insert those, so -O0 (which keeps them) left
#     every integer multiply two instructions too long.
ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
ASFLAGS := -EB -march=vr4300 -mabi=32 -no-pad-sections -O0 -Iinclude -I.
# The assembler's macros (glabel, endlabel, ...): tools/asm/macro.inc, part
# of the toolchain rather than of any component. Every hand-written .s
# includes it, and tools/asm_processor.py puts `.include "macro.inc"` at the
# top of every C object's assembly, so every gas run below has the directory.
ASMACROS := -Itools/asm
# Extra flags for tools/fixup_asm.py, set per TU. Empty for the game's own
# code; "--sdk" for the SDK library objects, whose assembler differs.
FIXUPFLAGS :=
# Set to 1 for an object that DEFINES uninitialised globals of the game's own
# (so far src/game/input.c; notes/STITCH_FREE.md). It is assembler and
# linker emulation, like fixup_asm.py, and belongs there as a flag; it is a
# one-line rewrite here only because tools/ was out of bounds for the
# experiment that introduced it.
#
# WHAT THE ROM SHOWS. A game object's uninitialised globals are ONE run in the
# order cc1 wrote their `.comm` / `.lcomm` lines (end of file, first
# declaration first), each aligned to 8 if it is 8 bytes or more, 4 if 4 or
# more, 2 if 2 or more. Globals other files use sit between ones only this
# file uses, and a 0x18-byte queue three files share sits at 8 mod 16.
#
# WHAT GNU as AND ld DO WITH THE SAME LINES. `.lcomm` is allocated in .bss in
# order with exactly that alignment ladder (with -G 0). `.comm` is not
# allocated by the assembler at all: ld lays an object's commons out after
# its .bss, sorted by alignment (--sort-common) and inside one alignment in
# hash-table order, with gas's alignment for a bare `.comm` (a power of two
# at or above the size, up to 16). Measured on this object: the block came
# out 0x8D0 bytes for the ROM's 0x8B8, D_801FA9E4 first and the 0x18-byte
# queue D_801FB268 at 0 mod 16, 6454 differing ranges
# (notes/stitchfree/bss_as_ld_commons_FAILS.patch is that attempt).
#
# So each `.comm name,size` becomes `.globl name` + an allocation in .bss in
# line order: the same symbol, still global, in the place the ROM has it.
# Each `.lcomm` (a static) gets the same allocation without the `.globl`.
#
# THE ALIGNMENT DEPENDS ON THE KIND, measured (notes/BSS_ALIGNMENT.md):
#   a GLOBAL (`.comm`): 8 if 8 bytes or more, 4 if 4 or more, 2 if 2 or more
#     -- gas's own `.lcomm` ladder. cameo.c shows it: two 0x24-byte
#     Joints other files use, at 0x801F95C8 and 0x801F95F0, the second on 8
#     right behind the first's end at 4 mod 8.
#   a STATIC (`.lcomm`): the largest power of two that DIVIDES the size, at
#     most 4. levelcode.c shows it: 12-byte Vec3fs at 4 mod 8 directly
#     behind other 12-byte objects (0x801FA6B4, 0x801FA6CC, 0x801FA6E4), which
#     the ladder would put on 8. Only that file uses them. game.c sets
#     the cap: its `TextEntry *D_801F8414[2]`, eight bytes the code needs as
#     one aggregate, sits at 4 mod 8 (an 8-byte object on 8 under "at most
#     8"); so do three s32 arrays whose sizes are multiples of 8.
# No rule on size alone fits both objects. gas's `.lcomm` takes no alignment
# on MIPS ELF, so the allocation is spelled out: `.section .bss`, `.align`,
# the label, `.space`, `.previous` (an `.lcomm` cc1 writes above a function
# for a function-local static must not leave the text in .bss).
#
# It must NOT be turned on for the SDK's objects: their commons follow the
# other rule (16 for a 0x18 queue), which is what ld does with a real `.comm`
# (io/siacs.c). The two libraries did not go through the same assembler.
COMM_IN_ORDER :=
# In a variable because the expression has commas, which $(if) would split on.
COMM_IN_ORDER_CMD = awk 'BEGIN { FS = "[\t,]+" } /^\t\.l?comm\t/ { s = $$4 + 0; k = ($$2 == ".comm") ? ((s >= 8) ? 3 : (s >= 4) ? 2 : (s >= 2) ? 1 : 0) : ((s % 4 == 0) ? 2 : (s % 2 == 0) ? 1 : 0); if ($$2 == ".comm") printf "\t.globl\t%s\n", $$3; printf "\t.section\t.bss\n\t.align\t%d\n%s:\n\t.space\t%d\n\t.previous\n", k, $$3, s; next } { print }' build/$*.fixed.s > build/$*.fixed2.s && mv build/$*.fixed2.s build/$*.fixed.s
# The SDK's counterpart, set to 1 per object. WHAT THE ROM SHOWS: an SDK
# object's commons are one run in the order cc1 wrote their `.comm` lines,
# each aligned to the power of two at or above its size, capped at 16 -- the
# alignment gas records for a bare `.comm`, so the same as ld's, but NOT
# ld's order: os/timerintr.c's five lie 4, 4, 8, 4, 16 and io/controller.c's
# six 16, 16, 4, 1, 16, 1, which no sort by alignment produces
# (notes/IO_REST_NOTES.md, correction 7; notes/SDK_DATA.md). So each
# `.comm name,size` becomes `.globl name` plus a definition in .bss behind an
# `.align` of that rule: the same global symbol, allocated by the assembler
# in line order. An object that also has `.lcomm` statics must be checked
# before it is switched on: gas allocates those as it meets them.
SDK_COMM_IN_ORDER :=
SDK_COMM_IN_ORDER_CMD = awk 'BEGIN { FS = "[\t,]+" } /^\t\.comm\t/ { s = $$4 + 0; a = 1; k = 0; while (a < s && a < 16) { a *= 2; k++ }; printf "\t.globl\t%s\n\t.section\t.bss\n\t.align\t%d\n%s:\n\t.space\t%d\n", $$3, k, $$3, s; next } { print }' build/$*.fixed.s > build/$*.fixed2.s && mv build/$*.fixed2.s build/$*.fixed.s
# The symbol scripts linked beside the layout. Every symbol an object
# references is defined by an object, except:
#   * linker_scripts/hardcoded_syms.txt: tracked, commented assignments --
#     addresses outside every object (the boot area, the RAM below the code
#     the game lays out by hand, the heap above .bss) and second names for
#     symbols objects define (aliases and offsets from a definition);
#   * $(ASSETS_SYMS): the asset region's names (D_B0xxxxxx), which the asset
#     pack assigns from the region actually linked, so they move with the
#     files;
#   * build/assets_check.ld: the ASSERT that the layout puts the region where
#     the pack laid it out. tools/asset_syms.py writes it, and fails if any
#     other script assigns an asset name or a raw asset address.
# splat's undefined_*_auto.txt (written by `make split`) are not read.
# The pack's names come first: hardcoded_syms.txt aliases two of them.
SYM_SCRIPTS  = $(ASSETS_SYMS) \
               linker_scripts/hardcoded_syms.txt \
               build/assets_check.ld

# --- the asset region ----------------------------------------------------------
# ROM 0xF6680 to the end of the cartridge is built from the extracted asset
# files, not cut from the ROM (tools/gloverassets/README.md):
#
#   baserom.z64 --extract--> $(ASSET_DUMP)/rom_files + manifest.json
#               --pack-----> build/assets.bin + build/assets_syms.ld
#               --objcopy--> build/assets.o, which the layout places
#
# Extraction runs once, when the manifest is missing (a clean tree, or
# `make split`), and never over an existing dump: rom_files/ is where edits
# go. It skips the PNG/OBJ/WAV views (`make assets-extract` writes them).
# Packing runs on every make, because no timestamp can tell it everything
# that matters (an edit reverted with an older mtime, a different
# ASSET_DUMP): FLA2 compressions are kept in build/assets_cache/ by content,
# so it takes well under a second unless a bank changed, and build/assets.bin
# is replaced only when its bytes change, so an unedited tree relinks nothing.
ASSET_DUMP     ?= assets_dump
ASSETS_TOOL    := PYTHONPATH=tools/gloverassets $(PYTHON) -m gloverassets
ASSET_MANIFEST := $(ASSET_DUMP)/manifest.json
ASSET_TOOL_PY  := $(wildcard tools/gloverassets/gloverassets/*.py)
ASSETS_BIN     := build/assets.bin
ASSETS_SYMS    := build/assets_syms.ld
ASSETS_O       := build/assets.o

# --- the boot code ----------------------------------------------------------
# ROM 0x40-0x1000 is IPL3, the boot code of the cartridge's CIC-6102 lockout
# chip: Nintendo's code, shipped on every cartridge of that CIC, checked by
# the PIF, not part of the game and not something this project can write as
# source. Like the assets it is extracted from your ROM, once, into a
# gitignored directory next to $(ASSET_DUMP)/, and linked from there; an
# existing file is never overwritten (delete it to extract again). The
# extraction checks it is the IPL3 this ROM has.
IPL3_DUMP ?= boot_dump
IPL3      := $(IPL3_DUMP)/ipl3_6102.bin
IPL3_SHA1 := b2afae246e1dab746bfb28cb346e2911965eefa1
IPL3_O    := build/ipl3.o

# -G 0 matches the -G 0 every object is compiled and assembled with. ld's own
# default is -G 8, and the MIPS backend uses that threshold to move any COMMON
# symbol of 8 bytes or fewer into a synthetic .scommon input section, which is
# laid out ahead of the object's COMMON block. That splits an object's commons
# into two runs in the wrong order: io/siacs.c's four-byte message buffer would
# land in .scommon and its 0x18 queue in COMMON, and under SUBALIGN(1) the
# queue would then sit four bytes past the buffer instead of sixteen. With
# -G 0 nothing is small and each object's commons form one run. No .sdata,
# .sbss or $gp-relative data exists in this ROM, so the flag changes nothing
# else -- verified byte-identical with it and no other change.
#
# --sort-common=ascending decides the order of the commons INSIDE one object.
# ld's default is no sort at all: it walks the link hash table, so the order is
# whatever the symbol names hash to. That is deterministic but arbitrary, and
# it is wrong -- with the default, io/siacs.c's buffer and queue come out in
# the ROM's order and io/piacs.c's identically declared pair come out reversed,
# which is 8 wrong bytes. "ascending" walks each object's commons in order of
# increasing alignment, and since GNU as gives a bare `.comm` the alignment
# "power of two at or above its size, capped at 16" (measured: 4 -> 4,
# 0x18 -> 16, 0x74 -> 16, 0x1000 -> 16), that puts a 4-byte message buffer at
# offset 0 and a 0x18-byte queue at 0x10 in both objects, which is what the
# ROM has. It is NOT a claim that the original linker sorted: the original
# allocated in order of appearance, and this flag reproduces that only for
# objects whose commons happen to be declared smallest-alignment-first. See
# notes/IO_REST_NOTES.md for io/leodiskinit.c, the one carved object where the
# two orders disagree.
LDFLAGS := -T $(LDSCRIPT) $(foreach f,$(SYM_SCRIPTS),-T $(f)) \
           -G 0 --sort-common=ascending \
           --no-check-sections --accept-unknown-input-arch \
           -Map $(MAP)

# RSP microcode (notes/MICROCODE.md). Each src/rsp/<name>.s is armips source
# for one microcode, which writes its IMEM text and DMEM data as two raw
# images; a two-section wrapper turns them into build/rsp/<name>.o, whose
# .text and .data the layout places (text at 0x8011C720 / 0x801BC710 up, data
# at 0x801F2640 up). The wrapper defines the SDK's names for the extents,
# <name>TextStart/TextEnd and <name>DataStart/DataEnd, which the OSTask setups
# in the C reference.
ARMIPS     ?= armips
# SN's hand-written exception code, src/sn/exception.s (at 0x8010D860), and
# the SN linker's debris between objects, src/sn/linker_debris.s, one section
# per piece, which the layout places behind the object each follows. Built to
# build/sn/ and not build/src/ on purpose: tools/progress.py counts anything
# under build/src/ as C.
C_FILES   := $(shell find -L src lib -name '*.c' 2>/dev/null)
# What is linked is what the layout names, in the layout's order (ld opens the
# files as it meets them, so no object goes on the command line), plus the
# libraries' archives, whose members the layout names as archive:member and
# ld loads by reference (see "the libraries" below). The pattern stops at a
# ':' so a member statement is not taken for a file.
O_FILES   := $(shell grep -oE 'build/[^ ():]+\.o' $(LDSCRIPT) | awk '!seen[$$0]++')

.PHONY: all split verify progress clean distclean check-tools objcheck symcheck layout-check \
        assets-extract assets-pack assets-verify assets-views

all: $(TARGET)

# --- split -------------------------------------------------------------------
# Also extracts the asset files if there is no dump yet (see "the asset region").
split: $(BASEROM) $(ASSET_MANIFEST)
	$(PYTHON) -m splat split glover.yaml

# splat's own linker script, which `make layout-check` compares the layout
# with. Re-split when the yaml changes, so the comparison is always against
# the current yaml (it also refreshes asm/, which the build does not read).
SPLAT_LD := build/splat/$(BASENAME).ld
$(SPLAT_LD): glover.yaml | $(BASEROM) $(ASSET_MANIFEST)
	$(PYTHON) -m splat split glover.yaml
	@touch $@

# --- assemble ----------------------------------------------------------------
# splat's disassembly (asm/, from `make split`) is not part of the link; this
# assembles one of its files on request, to compare against.
build/%.s.o: %.s
	@mkdir -p $(dir $@)
	$(AS) $(ASFLAGS) $(ASMACROS) -o $@ $<

# RSP microcode: armips writes the text and data images (the source opens
# TEXT_BIN and DATA_BIN; rspboot has no data and writes an empty one).
build/rsp/%.text.bin build/rsp/%.data.bin: src/rsp/%.s
	@mkdir -p build/rsp
	$(ARMIPS) -strequ TEXT_BIN build/rsp/$*.text.bin \
	          -strequ DATA_BIN build/rsp/$*.data.bin $<

build/rsp/%.o: build/rsp/%.text.bin build/rsp/%.data.bin
	{ printf '%s\n' '.section .text' '.globl $*TextStart' '$*TextStart:' \
	    '.incbin "build/rsp/$*.text.bin"' '.globl $*TextEnd' '$*TextEnd:'; \
	  if [ -s build/rsp/$*.data.bin ]; then printf '%s\n' '.section .data' \
	    '.globl $*DataStart' '$*DataStart:' '.incbin "build/rsp/$*.data.bin"' \
	    '.globl $*DataEnd' '$*DataEnd:'; fi; } | $(AS) $(ASFLAGS) -o $@ -

# SN's hand-written assembly: cpp for the register and offset names (GNU as
# has no COP0 register names), then GNU as like any other .s.
build/sn/%.o: src/sn/%.s
	@mkdir -p $(dir $@)
	$(CPP) -P -undef -x assembler-with-cpp $< | $(AS) $(ASFLAGS) $(ASMACROS) -o $@ -

# The rest of the hand-written assembly, which is source like the C: the
# cartridge header, crt0 (src/entry.s) and libultra's assembly objects. cpp
# for named constants, then GNU as at -O0 like asm/: every instruction,
# each nop included, is the file's own.
build/src/%.s.o: src/%.s
	@mkdir -p $(dir $@)
	$(CPP) -P -undef -x assembler-with-cpp -Iinclude -I$(dir $<) $< | $(AS) $(ASFLAGS) $(ASMACROS) -o $@ -

# C -> .s via the period cc1, then the move fixup, then assemble.
# GCC 2.7 emits "move $d,$s"; the period assembler expanded that to addu while
# GNU as expands it to or (0x00001821 vs 0x00001825). Without this rewrite every
# move in every function is one word off and the ROM stops matching.
# The tools are real inputs to this rule -- fixup_asm decides instruction bytes
# and section padding -- so they are prerequisites. Without them a change to
# fixup_asm.py leaves every already-built object stale and `make verify` passes
# on bytes the current tool would not produce.
build/%.c.o: %.c tools/fixup_asm.py tools/asm_processor.py
	@mkdir -p $(dir $@)
	$(PYTHON) tools/asm_processor.py strip $< build/$*.stripped.c
	# -I$(dir $<) so a quoted include resolves against the ORIGINAL source
	# directory. asm_processor strips into build/, so without it a library
	# object's own private header (siint.h, piint.h -- the SDK keeps them
	# beside the source, not in include/) is unreachable.
	#
	# -MMD -MP writes build/$*.d, the list of headers this object actually
	# included, which the -include below reads back. Without it a header is
	# not a prerequisite of anything: editing one rebuilt no object, and
	# `make verify` then passed on objects compiled from the old header.
	$(CPP) $(CPPFLAGS) $(INCLUDES) -I$(dir $<) -MMD -MP -MT $@ -MF build/$*.d build/$*.stripped.c -o build/$*.i
	$(CC1) build/$*.i -o build/$*.raw.s $(CC1FLAGS)
	$(PYTHON) tools/fixup_asm.py $(FIXUPFLAGS) build/$*.raw.s build/$*.fixed.s
	$(if $(COMM_IN_ORDER),$(COMM_IN_ORDER_CMD))
	$(if $(SDK_COMM_IN_ORDER),$(SDK_COMM_IN_ORDER_CMD))
	$(PYTHON) tools/asm_processor.py merge $< build/$*.fixed.s build/$*.s
	$(AS) $(ASFLAGS_C) $(ASMACROS) -o $@ build/$*.s

# --- IDO -----------------------------------------------------------------------
# Three objects were not compiled by the game's cc1 but by SGI's IDO: the audio
# sequencer, audio manager and synth/FX setup at [0x801BF800, 0x801C4030)
# (owner's ruling of 2026-12-09; notes/FUNCTION_REGIONS.md for how the ROM
# shows it, notes/IDO_AUDIO.md for everything below). IDO for these three only.
#
# Version and flags, measured against the ROM on leaf functions of
# sequencer.c (notes/IDO_AUDIO.md has the table):
#   * 7.1, not 5.3. func_801BF824 is 14/14 words under 7.1 with either of two
#     spellings and 4-5/15 under 5.3 with the same sources: 5.3 allocates the
#     masked byte to a fresh temporary and comes out a word longer.
#   * -O2. -O1 does not schedule (func_801BF824 0/19, func_801BF85C 2/10);
#     -O3 and -g3 both come out a word longer (func_801BF800 1/10 for 9).
#   * -mips2. -mips1 puts a load-delay nop behind every load whose result is
#     used next (func_801BF85C 5/10, func_801BFF40 4/9); the ROM has none.
#   * -G 0: every global is lui-addressed, as in the rest of the ROM.
#   * -Wab,-r4300_mul (as1's VR4300 multiply workaround) and -Xcpluscomm (//
#     comments) are the usual N64 IDO settings. Neither changed a byte of any
#     test compiled, integer, float and 64-bit multiplies included.
#
# IDO assembles its own output (cfe -> uopt -> ugen -> as1), and as1 is what
# schedules and fills delay slots, so the compiler is run all the way to an
# object; `cc -S` + GNU as would lose as1's scheduling. A GLOBAL_ASM pragma
# is therefore handled by the standard asm-processor (tools/asm-processor,
# vendored, public domain), not by tools/asm_processor.py: it compiles a
# placeholder of the right size and overwrites it with the function's .s
# assembled by GNU as. No fixup_asm.py pass: that tool rewrites cc1's output
# for the game's assembler, and IDO's as1 already wrote the final bytes.
#
# IDO's .text is a multiple of 16 bytes. The 8-, 8- and 12-byte zero runs
# that close the three objects are that padding, so they belong to the
# objects (glover.yaml has no pad_ segments between them).
IDO_CC      := tools/ido/cc
IDO_CFLAGS  := -c -non_shared -G 0 -Xcpluscomm -Wab,-r4300_mul -mips2 -O2 -Iinclude -Isrc -I.
IDO_ASFLAGS := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -Iinclude -I.
IDO_TUS := \
  src/audio/sequencer.c \
  src/audio/audiomgr.c \
  src/audio/synth.c
IDO_O_FILES := $(foreach f,$(IDO_TUS),build/$(f).o)

$(IDO_O_FILES): build/%.c.o: %.c tools/asm-processor/build.py tools/asm-processor/asm_processor.py tools/asm-processor/prelude.inc
	@mkdir -p $(dir $@)
	$(PYTHON) tools/asm-processor/build.py --asm-prelude tools/asm-processor/prelude.inc \
	  $(IDO_CC) -- $(AS) $(IDO_ASFLAGS) -- $(IDO_CFLAGS) -o $@ $<
	@# Header dependencies, from IDO's preprocessor (cc -M) on the real
	@# source; asm-processor writes its own .asmproc.d for the .s files.
	@$(IDO_CC) -M -Iinclude -I. -I$(dir $<) $< 2>/dev/null \
	  | sed 's|^[^:]*:|$@:|' > build/$*.d || rm -f build/$*.d
-include $(foreach f,$(IDO_O_FILES),$(f:.o=.asmproc.d))

# Header dependencies, one generated file per C object (see -MMD above). The
# stripped source is the preprocessor's main file, so every .d also names
# build/<x>.stripped.c; the empty rule keeps make from failing on one that is
# missing (it is rewritten by the recipe above every time the object builds).
build/%.stripped.c: ;
-include $(foreach f,$(C_FILES),build/$(f:.c=.d))

# --- the libraries -------------------------------------------------------------
# Each library is its own component (notes/LIBRARIES.md): lib/<name>/ holds
# its sources (src/), its public headers (include/) and its build file,
# lib/<name>/Makefile, which lists the sources, sets their flags and builds
# the archive. They are included here, so the tree is one make graph and a
# header edit rebuilds exactly the objects and archives it reaches; each also
# builds alone (`make -C lib/<name>`, or `make <name>` here). Included in link
# order: each adds its archive to LIB_ARCHIVES, which goes to ld in that
# order after the scripts (an archive only supplies what something before it
# needs, so a library comes after the ones that call it).
#
# ARCHIVE is the recipe for an archive of $^. Each object is stored under the
# SDK's member name, its source's stem plus .o (build/lib/libultra/src/io/
# vimgr.c.o -> vimgr.o), copied into <archive>.members/ under that name
# because ar stores the file's own name. Members go in in prerequisite order
# (each library lists its sources in the ROM's order), deterministically
# (D). Two objects with one member name would make the layout's
# archive:member statement ambiguous, so that fails.
GLOVER_TOP   := 1
LIB_ARCHIVES :=
member = $(patsubst %.c.o,%.o,$(patsubst %.s.o,%.o,$(notdir $(1))))
define ARCHIVE
@mkdir -p $(dir $@)
@dup="$$(printf '%s\n' $(foreach o,$^,$(call member,$(o))) | sort | uniq -d)"; \
  if [ -n "$$dup" ]; then echo "$@: more than one object would be member $$dup"; exit 1; fi
@rm -rf $@ $(@:.a=.members) && mkdir -p $(@:.a=.members)
@$(foreach o,$^,cp $(o) $(@:.a=.members)/$(call member,$(o)) &&) true
$(AR) rcsD $@ $(foreach o,$^,$(@:.a=.members)/$(call member,$(o)))
endef
LIBS := libgcc
include $(foreach l,$(LIBS),lib/$(l)/Makefile)
.PHONY: libs $(LIBS)
libs: $(LIB_ARCHIVES)

# --- per-file compiler flags -------------------------------------------------
# The game code (roughly vram 0x8013C920-0x8015C920) was built unoptimised:
# frame pointers, every local spilled and reloaded, unfilled delay slots. The
# library code higher up was built -O2. Compiling an -O0 file at -O2 silently
# produces a shorter function and shifts the whole ROM, so each file's level has
# to be pinned explicitly.
# Run 24's object, [0x8014F400, 0x80150110), and run 25's,
# [0x80150110, 0x80155B84). Both -O0, measured per object rather than
# inherited: all 4 functions of the first and all 15 of the second open with
# `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame setup) and spill their
# arguments to the frame pointer. Because BOTH are -O0 the opt-level oracle
# cannot place the seam between them -- see src/game/texbank.c for the three
# mechanisms that do. (These two replace three files: code_8014F510.c was a
# spurious split of run 24's object and code_8014FE88.c's head was 8 mod 16.)
build/src/game/texbank.c.o: CC1FLAGS  := -O0 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/texbank.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/texbank.c.o: COMM_IN_ORDER := 1
build/src/game/objbank.c.o: CC1FLAGS  := -O0 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/objbank.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/objbank.c.o: COMM_IN_ORDER := 1
# -G0 disables the small-data threshold. Without it cc1 puts short string
# literals ("NEAR", "doPolu") in .sdata with gp-relative addressing, while the
# ROM has every literal in .rdata alongside the jump tables. It is also what
# keeps a C object's .lcomm statics in ONE .bss block in declaration order --
# the fact the glover.yaml bss chain's address arithmetic assumes: with the
# default -G 8, gas routes each lcomm of 8 bytes or less into a separate .sbss,
# ld drops it silently under --no-check-sections, and only the text relocs
# scream ("'`'.sbss' referenced in section `.text': defined in discarded
# section"). That was io/pimgr.c's landing failure, fixed by its SDK_IO_TUS
# membership below; ASFLAGS_C carries the matching `-G 0` for gas itself.
# Run 26's object, [0x80155B90, 0x8015C34C). -O2, unlike its -O0 neighbour
# below, and this is the mechanism that fixed the object's head: `addu
# $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame setup) occurs 15 times in
# [0x80150110, 0x80155B90) -- once per function -- and NOT ONCE in
# [0x80155B90, 0x8015C350). The code here keeps values in $s0-$s5/$f20-$f25
# across calls and builds no $fp frame, which SN cc1 never does at -O0.
# (Was code_8015B524.c, a partial carve of this same object whose declared
# head was 4 mod 16. See src/game/collide.c for the full derivation.)
# The assembler stays at -O1 -- the ROM's delay slots after bc1t/bc1f are
# unfilled, so gas must still not swap branches.
build/src/game/collide.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/collide.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/collide.c.o: COMM_IN_ORDER := 1
# SN's PC file-server client, [0x8010C920, 0x8010D860) -- the compiled half
# of what was asm/main.s (notes/FUNCTION_REGIONS.md). -O2, measured: no
# `addu $fp,$sp,$zero` in the range, s-registers held across calls.
build/src/sn/libsn.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/sn/libsn.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
# Run 2's object, [0x8010E0D0, 0x80110518) -- the lowest C object in the ROM,
# above SN's hand-written host-comms and exception plumbing. -O2, measured:
# no `addu $fp,$sp,$zero` anywhere in the range.
build/src/game/menu.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .bss (notes/code_8010E0D0_DATA.md): -G 0 for gas and
# COMM_IN_ORDER, as at input.c.
build/src/game/menu.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/menu.c.o: COMM_IN_ORDER := 1
# Run 16's object in the staged reading, [0x80133900, 0x80133E60) -- the six
# animation functions that were asm/main2z.s. -O2, measured for this range:
# `addu $fp,$sp,$zero` (0x03A0F021) does not occur once in it (the nine in
# the object above are that object's lower boundary proof), func_80133900's
# first instruction is `addu $a3,$a0,$zero` with no frame at all, and
# func_80133B90 is three instructions. The assembler at -O1 like every game
# object. That the six are ONE object is not proved (glover.yaml); the flags
# are the same under any of the three readings.
build/src/game/anim.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/anim.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
# Run 17's object, [0x80133E60, 0x80139C34) -- the -O0 middle of the old
# main2z. -O0, measured, and the measurement is also this object's lower
# boundary proof: `addu $fp,$sp,$zero` (0x03A0F021) occurs 9 times in the
# range, one per function, and 0 times in [0x80133900, 0x80133E60) below.
build/src/game/input.c.o: CC1FLAGS  := -O0 -G0 -quiet
# This object DEFINES its uninitialised globals (notes/STITCH_FREE.md), which
# takes two things no other game object needs yet.
#
# `-G 0` for gas. cc1 -G0 writes `lw $2,D_801FAA1C` and leaves the addressing
# to the assembler, and gas's own default is -G 8: once the file itself holds
# `.comm D_801FAA1C,4`, gas knows the symbol is 8 bytes or less and assembles
# the access $gp-relative, one instruction for the ROM's two. Measured: the
# image came out 0xC bytes short and the link stopped on "relocation
# truncated to fit: R_MIPS_GPREL16 against `D_801FAA1C'". While every global
# was an `extern` gas never knew a size, which is why no game object has
# needed the flag. It is also what keeps every `.lcomm` in .bss (see -G0
# above).
#
# COMM_IN_ORDER. See the rule's comment.
build/src/game/input.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/input.c.o: COMM_IN_ORDER := 1
# Run 15's object, which has no text: the message tables and their strings
# (src/game/messages.c; notes/code_801EAB30_DATA.md). -G0 is what matters:
# without it cc1 would put its one 4-byte definition, D_801EACE0, in .sdata.
# The optimisation level cannot be measured (no code) and changes no data.
build/src/game/messages.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/messages.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O2 -Iinclude -I.
# The three-function CRC object, [0x80139C40, 0x80139D70). -O2, and measured
# for the object itself: no $fp frame in its 304 bytes, while BOTH neighbours
# are -O0 (9 frames below, 26 above). That sandwich is two of the four proofs
# this object's boundaries rest on -- see glover.yaml.
build/src/game/crc.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/crc.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
# Run 19's object, [0x8013FBC0, 0x801425C8) -- the Jalloc heap allocator.
# -O0, measured for this object: `addu $fp,$sp,$zero` (0x03A0F021) occurs
# exactly 13 times in the range, once per function, and not once from
# 0x801425D0 up (draw.c's object is -O2). That contrast is the seam.
build/src/game/jalloc.c.o: CC1FLAGS  := -O0 -G0 -quiet
build/src/game/jalloc.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
# Run 22's object, [0x80147000, 0x8014A5C0) -- the vector/matrix/quaternion
# maths layer. Optimised, measured for this object rather than inherited:
# there is not one `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0 frame setup)
# anywhere in the range, against 13 of them in draw.c's object two
# objects below. Assembler at -O1 as for every game TU.
# -O3 and not -O2: -O3 is -O2 plus -finline-functions, and this object is the
# one place in the game's code so far where the ROM shows the compiler
# inlining on its own. Every use of a function defined earlier in the file and
# under cc1's size limit is an expansion in place (nine callees, twenty-two
# sites); the six `jal`s the object makes into itself all go to a function
# defined LATER than the caller or over the limit. With -O3 and no `inline`
# keyword anywhere all 57 functions are byte-identical; with -O2 the same
# source differs in seven of them. The .c's header has the list.
build/src/game/maths.c.o: CC1FLAGS  := -O3 -G0 -quiet
# It defines its own .data (notes/code_80147000_DATA.md): -G 0 for gas.
build/src/game/maths.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
# The object above the SN record at 0x8015C34C. -O2, verified for this object
# and not inherited from its neighbour below: func_8015C580 keeps the loop
# counter and the SceneObj pointer in $s0/$s1 across two calls, builds no $fp
# frame, and fills the delay slots of the recursive tail calls with real work.
build/src/game/actor.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/actor.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I.
# The four objects carved out of the main1d blob (notes/MAIN1D_CARVE.md).
# All four are -O2, and that is MEASURED for the whole region rather than
# inferred from a neighbour: `addu $fp,$sp,$zero` (0x03A0F021, SN cc1's -O0
# frame setup) does not occur once in 0x8015C350-0x8017F200. It occurs 12
# times immediately above, in sched.c, which is why that object's head
# moved down to 0x8017F200 -- see glover.yaml.
#
# The ASSEMBLER stays at -O1 like every other game TU, and that is not
# cosmetic: at the default -O2 gas splits a store-to-global macro so its
# second half fills the preceding jr $ra delay slot, leaving the function four
# bytes short of the ROM's. In main1f that presented as 7587 differing ranges
# beginning in .rodata, nowhere near the functions involved.
build/src/game/camera.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c.
build/src/game/camera.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/camera.c.o: COMM_IN_ORDER := 1
build/src/game/player.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c.
build/src/game/player.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/player.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0x8710..0x9570 and its last literal,
# func_80177390's "thought.bmp", ends at 0x9568; the eight zero bytes up to
# sound.c's pair belong to no symbol. spimdisasm hangs them on that
# string, so they rode in func_80177390's migrated .s while it was assembly;
# the section's own trailing .align emits them now (as for sound.c
# below). With the function still a pragma the flag adds nothing: the run is
# already a multiple of sixteen.
build/src/game/player.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/sound.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/sound.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/sound.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0x9570..0x9780 and cc1's part of it ends at
# 0x977C, with func_80179524's last pooled double; the four zero bytes up to
# platform.c's pair are padding that no symbol owns. While func_80179524 was
# assembly they rode in its migrated .s; now that every function is C they have
# to be emitted, and a trailing .align in the section is the way
# (--pad-rodata16, as io/devmgr.c). Without it .rodata is 0x20C bytes and the
# whole image above it moves down by four.
build/src/game/sound.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/platform.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c.
build/src/game/platform.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/platform.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0x9780..0x9960 and its last literal ends
# at 0x9954; the twelve zero bytes up to sched.c's pair belong to no
# symbol, so the section's own trailing .align emits them (as for
# sound.c above).
build/src/game/platform.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/prof.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/prof.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/prof.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0x99A0..0x99D0: the 0x24-byte "$Revision:"
# pair and twelve zero bytes up to debug.c's pair, which belong to no
# symbol, so the section's own trailing .align emits them (as for
# sound.c above).
build/src/game/prof.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/sched.c.o: CC1FLAGS  := -O0 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/sched.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/sched.c.o: COMM_IN_ORDER := 1
# Its .rodata run is ROM 0x9960..0x99A0 and its last literal ("RDP") ends at
# 0x999C; the four zero bytes up to prof.c's pair belong to no symbol,
# so the section's own trailing .align emits them (as for sound.c).
build/src/game/sched.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/debug.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c.
build/src/game/debug.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/debug.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0x99D0..0x9BA0 and its last literal,
# func_80181DC8's 17-entry pool, ends at 0x9B9C; the zero word up to
# landload.c's pair belongs to no symbol, so the section's own trailing
# .align emits it (as for sound.c above; the two functions behind
# func_80181DC8 pool nothing, so the end of the section is the end of that
# pool). Until this line the same .align was an asm() statement in the .c.
build/src/game/debug.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/landload.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c.
build/src/game/landload.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/landload.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0x9BA0..0xA4F0 and its last literal,
# func_80188A5C's "Plat_Str", ends at 0xA4E8; the eight zero bytes up to
# light.c's pair belong to no symbol, so the section's own trailing
# .align emits them (as for sound.c above). They rode in the D_801094DC
# pragma while that string was assembly.
build/src/game/landload.c.o: FIXUPFLAGS := --pad-rodata16
# vram 0x80188F90-0x8018A9C8, between the "_imp_??_" and "@streamb" object-seam
# records. -O2, checked directly: no $fp frame anywhere in the range, delay
# slots carry real instructions, and loop values live in $s0-$s7/$fp across
# calls. Assembler stays at -O1 so gas neither fills nor swaps delay slots.
build/src/game/light.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/light.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/light.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0xA4F0..0xA590 and its last literal,
# func_8018A050's 8.0f, ends at 0xA584; the three zero words up to
# wind.c's pair belong to no symbol, so the section's own trailing
# .align emits them (as for sound.c above). Until this line the same
# .align was an asm() statement at the end of the .c.
build/src/game/light.c.o: FIXUPFLAGS := --pad-rodata16
# --- the fourteen objects carved out of main1f, vram 0x8018A9D0-0x801BC710 ---
# All -O2, and that is measured for the whole subsegment rather than inferred
# from a neighbour: there is not one "addu $fp, $sp, $zero" anywhere in main1f,
# so no function in any of the fourteen builds an -O0 frame pointer.
#
# The ASSEMBLER stays at -O1, which is not cosmetic. At the default -O2 gas
# splits a store-to-global macro so its second half fills the preceding
# "jr $ra" delay slot, which makes the function FOUR BYTES SHORTER than the
# ROM's and shifts every later symbol. func_8018A9D0 and func_8018A9F8 both
# hit this: each assembled to 0x24/0x64 instead of 0x28/0x68 and the ROM came
# out 8 bytes short, which presented as 7587 differing ranges starting in
# .rodata at ROM 0x1008 rather than as anything near the functions involved.
# The ROM keeps the nop, so the original assembler did not do the split.
build/src/game/wind.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/wind.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/wind.c.o: COMM_IN_ORDER := 1
build/src/game/collect.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/collect.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/collect.c.o: COMM_IN_ORDER := 1
build/src/game/spike.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/spike.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/spike.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0xA7D0..0xA810 and its last literal,
# func_8018E380's pool, ends at 0xA80C; the zero word up to puzzle.c's
# pair belongs to no symbol, so the section's own trailing .align emits it
# (as for sound.c above). It was a GLOBAL_ASM pragma for D_8010980C.
build/src/game/spike.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/puzzle.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/puzzle.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/puzzle.c.o: COMM_IN_ORDER := 1
# This object's .rodata run is ROM 0xA810..0xAA50 and its last literal,
# func_8018FF50's second jump table, ends at 0xAA48; the two zero words up to
# nme.c's pair belong to no symbol, so the section's own trailing
# .align emits them (as for sound.c above). They rode in that
# function's migrated .s while it was assembly.
build/src/game/puzzle.c.o: FIXUPFLAGS := --pad-rodata16
build/src/game/nme.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/nme.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/nme.c.o: COMM_IN_ORDER := 1
build/src/game/nmeai.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/nmeai.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/nmeai.c.o: COMM_IN_ORDER := 1
build/src/game/nmetype.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/nmetype.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/nmetype.c.o: COMM_IN_ORDER := 1
build/src/game/shadow.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/shadow.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/shadow.c.o: COMM_IN_ORDER := 1
build/src/game/bullet.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .bss: `-G 0` for gas and COMM_IN_ORDER, as input.c.
build/src/game/bullet.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/bullet.c.o: COMM_IN_ORDER := 1
build/src/game/ball.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c (the reasons are there).
build/src/game/ball.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/ball.c.o: COMM_IN_ORDER := 1
build/src/game/water.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c (the reasons are there).
build/src/game/water.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/water.c.o: COMM_IN_ORDER := 1
build/src/game/particle.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c (the reasons are there).
build/src/game/particle.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/particle.c.o: COMM_IN_ORDER := 1
build/src/game/worldobj.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c (the reasons are there).
build/src/game/worldobj.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/worldobj.c.o: COMM_IN_ORDER := 1
build/src/game/cheat.c.o: CC1FLAGS  := -O2 -G0 -quiet
# Defines its own .data and .bss: `-G 0` for gas and COMM_IN_ORDER, as
# input.c above (the reasons are there).
build/src/game/cheat.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/cheat.c.o: COMM_IN_ORDER := 1
# The three IDO-compiled audio objects at [0x801BF800, 0x801C4030), carved out
# of what was counted as RSP microcode (notes/FUNCTION_REGIONS.md). These are
# built by IDO 7.1, not by cc1: see the IDO_TUS rule below.
# HUD / sprite-and-bank cluster. -O2: loop-invariant constants are hoisted into
# $a1-$t0 above the loop, induction variables are strength-reduced (+0x90 per
# iteration instead of a multiply), every delay slot is filled, and no function
# keeps a $fp frame -- func_8014D66C's $fp is an ordinary pointer register.
build/src/game/screen.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data (notes/code_8014A5C0_DATA.md): -G 0 for gas.
build/src/game/screen.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/main.c.o: CC1FLAGS  := -O0 -G0 -quiet
# It defines its own .data (notes/code_80139D70_DATA.md): -G 0 for gas, as at
# input.c. Measured: without it the object's text grows by two words.
build/src/game/main.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/text.c.o: CC1FLAGS  := -O0 -G0 -quiet
# It defines its own .data (notes/code_80145680_DATA.md): -G0 for cc1 and
# -G 0 for gas, or its scalars go to a .sdata the link discards.
build/src/game/text.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
# The two -O0 objects of the carved `main` blob. Measured, not inferred: 28 of
# savegame.c's functions and 3 of lzss.c's build a real frame with
# "addu $fp, $sp, $zero" and spill their incoming arguments to it, while every
# neighbouring object on both sides has no $fp frame anywhere. See
# notes/MAIN_CARVE.md and each file's header. Assembler stays at -O1 so gas
# neither fills the -O0 delay slots nor swaps branches.
build/src/game/savegame.c.o: CC1FLAGS  := -O0 -G0 -quiet
# It defines its own .data and .bss (notes/code_80132940_DATA.md): -G 0 for gas
# and COMM_IN_ORDER, for the reasons given at input.c below.
build/src/game/savegame.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/savegame.c.o: COMM_IN_ORDER := 1
build/src/game/lzss.c.o: CC1FLAGS  := -O0 -G0 -quiet
# It defines its own .data and .bss (notes/code_8012C2B0_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/lzss.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/lzss.c.o: COMM_IN_ORDER := 1
# audioinit.c is -O2 but still needs the ASSEMBLER at -O1: func_80132880's
# epilogue is "addiu $sp / jr $ra / nop" in the ROM, i.e. the delay slot is
# left empty, and gas -O2 fills it. Measured, not assumed -- the same C is
# 42/45 at gas -O2 and 45/45 at gas -O1. And cc1 at -G0: func_801326F0 keeps
# global addresses in $s registers across calls, which cc1 does only when it
# cannot reach them $gp-relative -- 16/100 without -G0, 100/100 with it;
# func_80132880 is 45/45 either way.
build/src/game/audioinit.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss word and block: -G 0 for gas, as at
# input.c below (one .bss variable, so COMM_IN_ORDER changes nothing
# and is set for the same reason the others are).
build/src/game/audioinit.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/audioinit.c.o: COMM_IN_ORDER := 1
# The three text-less objects at the bottom of .data (src/game/acostab.c,
# src/game/atantab.c, src/game/memmap.c; notes/LOW_DATA_TABLES.md). Data
# only: -G0 so no definition goes to .sdata; the level changes no data.
build/src/game/acostab.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/acostab.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O2 -Iinclude -I.
build/src/game/atantab.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/atantab.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O2 -Iinclude -I.
build/src/game/memmap.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/memmap.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O2 -Iinclude -I.
# The text-less sound-effect object (src/game/sfxdata.c). Data only: -G0 so
# no definition goes to .sdata; the optimisation level changes no data.
build/src/game/sfxdata.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/game/sfxdata.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O2 -Iinclude -I.
# levplat.c. -O2: no function in the range builds an $fp frame, values
# live in $s0-$s3/$f20-$f23 across calls and delay slots are filled. The
# assembler must stay at -O1, and that was measured here rather than inherited:
# every one of this object's seven functions ends with an unfilled `jr $ra`
# delay slot, which gas -O2 fills with the stack adjustment. func_8011BCB8
# reads 39/42 at gas -O2 and is byte-exact at -O1.
build/src/game/levplat.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss (notes/code_8011AB30_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/levplat.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/levplat.c.o: COMM_IN_ORDER := 1
# slotsel.c and options.c, two more objects of the carved `main` blob.
# -O2 (as recorded in their headers: no $fp frame, values in $s0-$s2 across
# calls, delay slots filled). Assembler at -O1 like the rest of the blob, and
# -G0 so their globals are lui-addressed as in the ROM.
build/src/game/slotsel.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .bss (notes/code_80110520_DATA.md): -G 0 for gas and
# COMM_IN_ORDER, as at input.c.
build/src/game/slotsel.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/slotsel.c.o: COMM_IN_ORDER := 1
build/src/game/options.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss (notes/code_80117020_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/options.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/options.c.o: COMM_IN_ORDER := 1
# records.c. -O2 with gas at -O1, measured: func_80116F4C is byte-exact
# at gas -O1 and 21/51 with a length mismatch at -O2 (gas splits the lui/lw
# of a global load into the jal delay slots the ROM leaves unfilled), and
# func_80115144 is 33/33 at -O1 against 30/33 at -O2.
build/src/game/records.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .bss (notes/code_80114740_DATA.md): -G 0 for gas and
# COMM_IN_ORDER, as at input.c.
build/src/game/records.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/records.c.o: COMM_IN_ORDER := 1
# title.c, the same flags as the other objects carved out of `main`;
# its one C function, func_80112F58, is byte-exact under them.
build/src/game/title.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .bss (notes/code_80112830_DATA.md): -G 0 for gas and
# COMM_IN_ORDER, as at input.c.
build/src/game/title.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/title.c.o: COMM_IN_ORDER := 1
# namescr.c, levplat.c's lower neighbour. -O2, and the assembler at -O1, measured:
# func_8011A85C and func_8011A900 leave the delay slot of every jal before the
# epilogue unfilled; at gas -O2 the store of the fade pair moves into one and
# func_8011A900 comes out 37 words against 39, at -O1 both are byte-exact.
build/src/game/namescr.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss (notes/code_80118B70_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/namescr.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/namescr.c.o: COMM_IN_ORDER := 1
# game.c, the largest object of the carved `main` blob (0xE4D0 bytes,
# 48 functions). -O2: no function in the range builds an $fp frame, values
# live in $s0-$s7 across calls, loops are strength-reduced and delay slots are
# filled. The assembler must stay at -O1: at -O2 gas splits the lui/sw macro
# of a store to a global so its second half fills the `jr $ra` delay slot,
# which makes func_8011FD64 come out four bytes short (measured: 7/7 words at
# gas -O1, 6 words and a length mismatch at gas -O2).
build/src/game/game.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss (notes/code_8011C7F0_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/game.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/game.c.o: COMM_IN_ORDER := 1
# Run 9 is ROM 0x1DC0..0x2890 and its last literal, func_80129AFC's 8.0f, ends
# at 0x288C; the four zero bytes up to the next object's pool belong to no
# symbol. They rode in func_80129AFC's migrated .s (behind D_80101888) while
# that function was assembly; now that it is C the section's own trailing
# .align emits them (as for sound.c below).
build/src/game/game.c.o: FIXUPFLAGS := --pad-rodata16
# cameo.c (10 functions). -O2 per its header. The assembler must stay at
# -O1, measured: func_8012ACC0 ends with the store to D_801F9688 before an
# unfilled `jr $ra` delay slot, which gas -O2 fills (8 words and a length
# mismatch at gas -O2, 9/9 at -O1).
build/src/game/cameo.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss (notes/code_8012ACC0_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/cameo.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/cameo.c.o: COMM_IN_ORDER := 1
# levelcode.c (13 functions, 0x6110 bytes). -O2: none of the thirteen has
# "addu $fp, $sp, $zero" (its lower neighbour lzss.c is -O0, which is
# part of what proves that boundary), values live in $s0-$s7 across calls and
# delay slots are filled. Assembler at -O1 like the rest of the blob.
build/src/game/levelcode.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data and .bss (notes/code_8012C5E0_DATA.md): -G 0 for
# gas and COMM_IN_ORDER, as at input.c.
build/src/game/levelcode.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
build/src/game/levelcode.c.o: COMM_IN_ORDER := 1
# -O2, verified rather than inferred from the neighbours: the 33 functions
# below 0x801425D0 all build an $fp frame and spill their arguments, and not
# one of the 12 functions from 0x801425D0 to 0x80145674 mentions $fp. They
# keep values in $s0-$s3 and $f20-$f25 across calls, fill delay slots, and
# hoist loads above the stack-pointer adjustment -- none of which SN cc1 does
# at -O0. Assembler stays -O1 so gas neither fills nor swaps on its own.
build/src/game/draw.c.o: CC1FLAGS  := -O2 -G0 -quiet
# It defines its own .data (notes/code_801425D0_DATA.md): -G 0 for gas.
build/src/game/draw.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O1 -Iinclude -I.
# The N64 SDK sprite library's sprite.c, vram 0x801CC0D0-0x801CE2E4. Named by
# the "sprite.c" __FILE__ string its assert passes to func_801CA030.
# -O2, verified for this object and not inferred from a neighbour: neither of
# the two big functions builds an $fp frame (func_801CC118 stores $fp at
# 0x70($sp) and func_801CD578 at 0x78($sp) as ordinary callee-saved
# registers, and neither ever copies $sp into it), incoming arguments are
# copied straight into $t5/$t8 instead of being spilled, $s0-$s7 and
# $f20-$f24 hold values across the calls, the scissor bounds are hoisted out
# of the tile loop, and the delay slot of the jal to the assert handler
# carries a real store. Assembler stays at -O1, as for every other -O2 file
# here, so gas neither fills nor swaps delay slots of its own accord.
build/src/sp/sprite.c.o: CC1FLAGS  := -O2 -G0 -quiet
# The assembler for this object is NOT the one the game's own code went
# through. Measured over the ROM's .text, a coprocessor move followed by an
# instruction that uses its destination is separated by a nop 170 times out of
# 174 above vram 0x801BF918 and never once (0/1118) below 0x801BB6A0 -- the
# libraries were assembled for an ISA without cop interlocks and the game code
# for the vr4300, which has them. "-march=mips2" makes GNU as insert exactly
# those nops. It also assembles "s.d"/"l.d" as real sdc1/ldc1, which this
# object's prologue has and the game's code does not, and with "-G 0" it
# expands "li.s" inline as lui(/ori)/mtc1 instead of pooling the value, which
# is why this object's .rodata run holds only the two assert strings.
# fixup_asm's own s.d and li.s rewrites must be disabled for the same reason;
# see --sdk there.
build/src/sp/sprite.c.o: ASFLAGS_C := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
# sprite.c now carries its own .rodata: spDraw's pooled "EX\0" + "sprite.c\0"
# (13 bytes). --pad-rodata16 supplies the three trailing pad bytes to close the
# 16-byte subsegment at 0x8010C660, the same machinery devmgr/sirawdma use.
# --hilo-pad too: the SDK assembler's MIPS-I HI/LO hazard padding (nop at a $L label
# directly above a mult/div; nop window ahead of a noreorder block after mflo) -- rule 9
build/src/sp/sprite.c.o: FIXUPFLAGS := --sdk --pad-rodata16 --hilo-pad
# The sprite library's one-function objects below sprite.c, vram
# 0x801CC010-0x801CC0CC. Same library, so the same compiler level and the same
# assembler regime as sprite.c above: -O2 -G0, -march=mips2 -G 0 with gas at
# -O2, and fixup_asm --sdk --hilo-pad. --pad-rodata16 is left off because none
# of them emits any .rodata. What actually bites is --sdk in spscale.c, whose
# 1.0f is an inline lui/mtc1 and whose two FP compare/branch sites carry the
# SDK assembler's hazard nops; none of the three multiplies or divides, so
# --hilo-pad has nothing to act on and is set only to keep the library's
# objects on one configuration.
SDK_SP_TUS := \
  src/sp/color.c \
  src/sp/clearattribute.c \
  src/sp/spscale.c

$(foreach f,$(SDK_SP_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_SP_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
$(foreach f,$(SDK_SP_TUS),build/$(f).o): FIXUPFLAGS := --sdk --hilo-pad
# The SI/SP/PI raw-access accessors. Each is one function, which is the whole
# object, and each is the assert() caller that names its own file. -O2 (no $fp
# frame, arguments held in $s0-$s3 across the calls, delay slots carrying real
# work) and the assembler at -O2 to match, which is what splits the store
# macros so their second half can fill a branch's delay slot.
# -G0 is load-bearing here and not merely conventional: the assert pair is a
# 3-byte string ("EX") and a ~12-byte one, both under the default 8-byte
# small-data threshold, so without it cc1 puts them in .sdata behind
# gp-relative addressing while the ROM addresses them with lui/addiu out of
# .rodata.
build/src/libultra/io/sprawdma.c.o:   CC1FLAGS  := -O2 -G0 -quiet
build/src/libultra/io/sprawdma.c.o:   ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libultra/io/sirawread.c.o:  CC1FLAGS  := -O2 -G0 -quiet
build/src/libultra/io/sirawread.c.o:  ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libultra/io/sirawwrite.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/src/libultra/io/sirawwrite.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libultra/io/pirawread.c.o:  CC1FLAGS  := -O2 -G0 -quiet
build/src/libultra/io/pirawread.c.o:  ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
# devmgr.c: -G0 for the same reason; --pad-rodata16 because its .rodata run is
# the seven-entry jump table (28 bytes) and the fourth byte of the pad to the
# next object's 16-aligned run is inside the range it now owns (0x8010C70C).
build/src/libultra/io/devmgr.c.o:     CC1FLAGS  := -O2 -G0 -quiet
build/src/libultra/io/devmgr.c.o:     ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libultra/io/devmgr.c.o:     FIXUPFLAGS := --pad-rodata16
build/src/libultra/io/sirawdma.c.o:   CC1FLAGS  := -O2 -G0 -quiet
build/src/libultra/io/sirawdma.c.o:   ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2 -Iinclude -I.

# The AI, SP and VI objects of the SDK's io library, plus os/getthreadpri.c and
# os/virtualtophysical.c. All -O2, and all assembled the way the rest of the SDK
# library objects are (-march=mips2 -G 0 plus fixup_asm --sdk), because these
# objects went through the SDK's assembler and not the game's: see the note on
# src/libsprite/sprite.c above for the measurement that distinguishes the two.
# None of these particular functions contains a coprocessor move, an s.d or an
# li.s, so the three behaviours --sdk selects happen not to bite here -- the
# flags are set this way because that is the configuration each function was
# scored under, not because a difference was observed.
SDK_IO_TUS := \
  src/libultra/io/aigetlen.c \
  src/libultra/io/aisetfreq.c \
  src/libultra/io/aisetnextbuf.c \
  src/libultra/io/ai.c \
  src/libultra/io/sptask.c \
  src/libultra/io/sp.c \
  src/libultra/io/spsetstat.c \
  src/libultra/io/spsetpc.c \
  src/libultra/io/sptaskyield.c \
  src/libultra/io/spgetstat.c \
  src/libultra/io/vigetcurrframebuf.c \
  src/libultra/io/vi.c \
  src/libultra/io/vigetnextframebuf.c \
  src/libultra/io/vimgr.c \
  src/libultra/io/vitbl.c \
  src/libultra/io/vimodentsclan1.c \
  src/libultra/io/vimodepallan1.c \
  src/libultra/io/vimodempallan1.c \
  src/libultra/io/vigetcurrcontext.c \
  src/libultra/io/visetevent.c \
  src/libultra/io/visetmode.c \
  src/libultra/io/visetspecial.c \
  src/libultra/io/visetyscale.c \
  src/libultra/io/viswapbuf.c \
  src/libultra/io/viswapcontext.c \
  src/libultra/io/viblack.c \
  src/libultra/io/si.c \
  src/libultra/io/contreaddata.c \
  src/libultra/io/controller.c \
  src/libultra/io/pirawdma.c \
  src/libultra/io/pimgr.c \
  src/libultra/io/epidma.c src/libultra/io/pidma.c \
  src/libultra/io/pigetcmdq.c \
  src/libultra/io/cartrominit.c \
  src/libultra/io/leodiskinit.c \
  src/libultra/io/leointerrupt.c \
  src/libultra/io/driverominit.c \
  src/libultra/io/siacs.c \
  src/libultra/io/piacs.c \
  src/libultra/io/epirawdma.c \
  src/libultra/io/epirawwrite.c \
  src/libultra/io/epirawread.c \
  src/libultra/io/conteepprobe.c \
  src/libultra/io/conteepwrite.c \
  src/libultra/io/conteepread.c \
  src/libultra/io/conteeplongwrite.c \
  src/libultra/io/conteeplongread.c \
  src/libultra/os/getthreadpri.c \
  src/libultra/os/virtualtophysical.c

# The SDK's libc, vram 0x801D1D00-0x801D3B60. Same assembler configuration as
# the rest of the library region (-march=mips2 -G 0 plus fixup_asm --sdk) and
# -O2, both measured per object rather than inherited: every loop here is
# rotated with its test at the bottom and its delay slots filled, none of the
# functions builds an $fp frame, and _Printf/_Putfld/_Ldtob hold their state in
# $s0-$s7 across calls. -G0 matters for xprintf.c and xldtob.c, whose string
# literals (" +-#0", "hlL", "NaN", "Inf", "0") are all under the default 8-byte
# small-data threshold and would otherwise go to .sdata behind $gp where the
# ROM addresses them with lui/addiu out of .rodata.
SDK_LIBC_TUS := \
  src/libultra/libc/string.c \
  src/libultra/libc/sprintf.c \
  src/libultra/libc/ldiv.c \
  src/libultra/libc/xprintf.c \
  src/libultra/libc/xlitob.c \
  src/libultra/libc/xldtob.c

$(foreach f,$(SDK_LIBC_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_LIBC_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
$(foreach f,$(SDK_LIBC_TUS),build/$(f).o): FIXUPFLAGS := --sdk

# xlitob.c owns .data (its two digit strings) and its run ends eleven bytes
# short of the next object's 16-byte boundary. Those bytes can only come from a
# trailing alignment directive in this object's own .data, because an
# alignment directive is content and survives the output section's SUBALIGN(1)
# where a section attribute does not -- the same reason io/aisetnextbuf.c needs
# it. xprintf.c is now in the same book for the same reason (spaces/zeroes at
# 0x801F5600, 72 content bytes padded to the boundary at 0x801F5650), and
# xldtob.c gained it at its 2026-10-30 landing with --no-pool-doubles.
build/src/libultra/libc/xlitob.c.o: FIXUPFLAGS := --sdk --pad-data16
build/src/libultra/libc/xprintf.c.o: FIXUPFLAGS := --sdk --pad-data16

$(foreach f,$(SDK_IO_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_IO_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
$(foreach f,$(SDK_IO_TUS),build/$(f).o): FIXUPFLAGS := --sdk
# The four N64 SDK libaudio objects: env.c, reverb.c, save.c and synthesizer.c.
# Same regime as libsprite/sprite.c above, and for the same reasons -- these
# objects went through the SDK's own assembler, not the one the game's code
# used. -march=mips2 restores the coprocessor-hazard nops, assembles l.d/s.d as
# real ldc1/sdc1, and with -G 0 expands li.s inline instead of pooling it;
# fixup_asm's matching rewrites are disabled by --sdk. -G0 on cc1 keeps the
# short assert strings ("EX") out of .sdata, where the ROM addresses them out
# of .rodata with lui/addiu.
# --no-construct-floats is load-bearing and specific to these four objects. cc1
# emits every f64 constant as a "li.d", and GNU as normally builds one inline
# from two mtc1s whenever the low word is zero -- which is true of 0.5, so the
# 0.5 in _timeToSamples came out as lui/mtc1/mtc1 where the ROM has a pooled
# ldc1. The flag makes as put every li.d in the literal pool, which is what the
# period assembler did. It does not affect li.s: fixup_asm --sdk has already
# expanded those inline, so as never sees one.
build/src/libaudio/env.c.o:         CC1FLAGS   := -O2 -G0 -quiet
build/src/libaudio/env.c.o:         ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libaudio/env.c.o:         FIXUPFLAGS := --sdk
build/src/libaudio/reverb.c.o:      CC1FLAGS   := -O2 -G0 -quiet
build/src/libaudio/reverb.c.o:      ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libaudio/reverb.c.o:      FIXUPFLAGS := --sdk
build/src/libaudio/save.c.o:        CC1FLAGS   := -O2 -G0 -quiet
build/src/libaudio/save.c.o:        ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libaudio/save.c.o:        FIXUPFLAGS := --sdk
build/src/libaudio/synthesizer.c.o: CC1FLAGS   := -O2 -G0 -quiet
build/src/libaudio/synthesizer.c.o: ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2 -Iinclude -I.
# --pad-rodata16: cc1's pool is 0x32 bytes and the original object's run is
# 0x40, fourteen zero bytes of padding to the 16-byte line (was a GLOBAL_ASM
# blob in the .c).
build/src/libaudio/synthesizer.c.o: FIXUPFLAGS := --sdk --pad-rodata16
# The rest of libaudio, carved out of 0x801C7EB0-0x801CBF70. Identical regime
# to the four above; listed as a variable because there are a dozen of them.
SDK_LIBAUDIO_TUS := \
	src/libaudio/auxbus.c \
	src/libaudio/drvrnew.c \
	src/libaudio/filter.c \
	src/libaudio/heapalloc.c \
	src/libaudio/heapinit.c \
	src/libaudio/load.c \
	src/libaudio/mainbus.c \
	src/libaudio/resample.c \
	src/libaudio/sl.c \
	src/libaudio/synaddplayer.c \
	src/libaudio/synallocvoice.c \
	src/libaudio/synallocfx.c \
	src/libaudio/synsetfxmix.c \
	src/libaudio/synsetpan.c \
	src/libaudio/synsetpitch.c \
	src/libaudio/synsetvol.c \
	src/libaudio/synstartvoice.c \
	src/libaudio/synstopvoice.c
$(foreach f,$(SDK_LIBAUDIO_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_LIBAUDIO_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2 -Iinclude -I.
$(foreach f,$(SDK_LIBAUDIO_TUS),build/$(f).o): FIXUPFLAGS := --sdk
# drvrnew.c owns a .rodata run (two per-function pools and alFxNew's jump
# table) that ends eight bytes short of env.c's 16-byte line; the trailing
# .align 4 supplies them. Must follow the SDK_LIBAUDIO_TUS line it overrides.
build/src/libaudio/drvrnew.c.o: FIXUPFLAGS := --sdk --pad-rodata16
# The assert handler at 0x801CA030, which every asserting SDK object calls. It
# is two words and holds no constants, so it needs the --sdk assembler regime
# but not --no-construct-floats.
build/src/libultra/debug/assert.c.o: CC1FLAGS   := -O2 -G0 -quiet
build/src/libultra/debug/assert.c.o: ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
build/src/libultra/debug/assert.c.o: FIXUPFLAGS := --sdk
# The os/ kernel layer, vram 0x801C62B0-0x801C7D8C. Same build as the io
# objects above and for the same reason: these went through the SDK's
# assembler, so -march=mips2 -G 0 plus fixup_asm --sdk. Most of the os block is
# hand-written assembly in the SDK and is carved as asm subsegments instead;
# only the genuinely compiled objects appear here.
SDK_OS_TUS := \
  src/libultra/os/createmesgqueue.c \
  src/libultra/os/gettime.c \
  src/libultra/os/thread.c \
  src/libultra/os/resetglobalintmask.c \
  src/libultra/os/setglobalintmask.c \
  src/libultra/os/yieldthread.c \
  src/libultra/os/seteventmesg.c \
  src/libultra/os/settimer.c \
  src/libultra/os/stopthread.c \
  src/libultra/os/destroythread.c \
  src/libultra/os/setthreadpri.c \
  src/libultra/os/sendmesg.c \
  src/libultra/os/recvmesg.c \
  src/libultra/os/createthread.c \
  src/libultra/os/timerintr.c \
  src/libultra/os/jammesg.c \
  src/libultra/os/startthread.c \
  src/libultra/os/initialize.c \
  src/libultra/os/kdebugserver.c

$(foreach f,$(SDK_IO_TUS) $(SDK_OS_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_IO_TUS) $(SDK_OS_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2 -Iinclude -I.
$(foreach f,$(SDK_IO_TUS) $(SDK_OS_TUS),build/$(f).o): FIXUPFLAGS := --sdk

# Two objects have to emit the padding the ORIGINAL linker put between their
# section and the next one. Splat's script carries SUBALIGN(1) on the output
# section, which overrides the 16-byte alignment our objects still declare, so
# the only way to get those bytes is to make them content: fixup_asm appends a
# trailing ".align 4", and gas lays the fill into the section where SUBALIGN
# cannot touch it. See the note on the flags in tools/fixup_asm.py.
#
#   aisetnextbuf.c  .data is one byte (its static) and the run to io/vi.c's
#                   data at 0x801F4700 is sixteen.
#   sirawdma.c      .rodata is the fifteen bytes of its assert pair and the run
#                   to pirawread.c's pool at 0x8010C6E0 is sixteen.
build/src/libultra/io/aisetnextbuf.c.o: FIXUPFLAGS := --sdk --pad-data16
build/src/libultra/io/sirawdma.c.o:     FIXUPFLAGS := --pad-rodata16
#   sprawdma.c      .rodata is the fifteen bytes of its assert pair; it used to
#                   carry viswapcontext.c's constant as a blob just to get the
#                   sixteenth byte out of spimdisasm's .align.
#   viswapcontext.c .rodata is the 8-byte 2^32 its u32-to-float conversion
#                   pools, and the run to sirawread.c's pool is sixteen.
build/src/libultra/io/sprawdma.c.o:      FIXUPFLAGS := --pad-rodata16
# xldtob.c: fixup's inline .rdata pool is WRONG for this TU. fixup writes the
# pool mid-stream (.rdata/.align/.word/.text) and GNU as emits a hazard nop
# across the section switch -- in _Ldtob, li.d $f22,1e8 follows two
# mtc1 $0,$f24/$f25 and gains a nop the ROM does not have. So this TU takes
# the ASSEMBLER's pooling route instead. The choice was genuinely open here
# (_Ldunscale is byte-exact and has no FP constants) and is settled by
# measurement. See MATCHING_GUIDE: the claim that the two routes leave .text
# identical was wrong.
build/src/libultra/libc/xldtob.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16
build/src/libultra/libc/xldtob.c.o: ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections --no-construct-floats -O2 -Iinclude -I.
build/src/libultra/io/viswapcontext.c.o: FIXUPFLAGS := --sdk --pad-rodata16
# The SDK objects whose .data was cut out of the blobs on feat/data-sdk
# (notes/SDK_DATA.md). Each object's .data ends short of the 16-byte line where
# the next object's starts, and the zero bytes between are the original
# linker's alignment, emitted from the object as aisetnextbuf.c's are.
SDK_DATA16_TUS := \
  src/libultra/os/initialize.c \
  src/libultra/os/thread.c \
  src/libultra/os/timerintr.c \
  src/libaudio/reverb.c \
  src/libaudio/sl.c \
  src/libultra/io/vimgr.c \
  src/libultra/io/siacs.c \
  src/libultra/io/controller.c \
  src/libultra/io/pimgr.c \
  src/libultra/io/piacs.c \
  src/libultra/io/vi.c
$(foreach f,$(SDK_DATA16_TUS),build/$(f).o): FIXUPFLAGS := --sdk --pad-data16
# Objects whose commons are allocated in line order (see SDK_COMM_IN_ORDER).
build/src/libultra/os/timerintr.c.o: SDK_COMM_IN_ORDER := 1
build/src/libultra/io/controller.c.o: SDK_COMM_IN_ORDER := 1
build/src/libultra/io/leodiskinit.c.o: SDK_COMM_IN_ORDER := 1
# The same for .rodata: each pool ends short of the next object's 16-byte line
# and the zeros between are the object's trailing .align, not a blob.
build/src/libultra/io/aisetfreq.c.o: FIXUPFLAGS := --sdk --pad-rodata16
build/src/libaudio/resample.c.o: FIXUPFLAGS := --sdk --pad-rodata16
build/src/sp/sprite.c.o: FIXUPFLAGS := --sdk --pad-rodata16 --pad-data16 --hilo-pad
# The gu (graphics utility) objects, vram 0x801C4030-0x801C61A0. Same build as
# the io objects above and for the same reason, but here the three behaviours
# --sdk selects are all load-bearing rather than incidental, because this is
# matrix and trig code:
#   * real ldc1/sdc1 -- every one of these objects loads a double or spills an
#     $f20+ register, and the swc1/lwc1 pair the non-SDK path writes would
#     double the instruction count of every constant load;
#   * li.s expanded inline as lui/mtc1 -- which is why guMtxIdentF's 1.0 and
#     guMtxF2L's 65536.0 are in the instruction stream and not in .rodata;
#   * li.d pooled into .rodata rather than built inline -- which is where
#     cosf.c's and sinf.c's two copies of 0.5 and all eight of
#     perspective.c's doubles come from. That is the --no-construct-floats
#     below, not a fixup_asm rewrite: GNU as materialises any double whose low
#     word is zero from two mtc1s, and 0.5, 2.0 and 131072.0 are all of that
#     shape. All three objects come out byte-identical in .text AND .rodata
#     with the flag and wrong without it.
# Two hazard rules the SDK's assembler applies and GNU as does not were also
# measured here and are documented in fixup_asm.py: the FP compare/branch nop
# is doubled when the branch's delay slot is filled (25 of 25 sites above
# 0x801C4030, against 19 of 19 single where it is empty, and always single in
# the game's own code), and both the coprocessor-move and the multiply hazards
# reach across a filled delay slot.
SDK_GU_TUS := \
  src/libultra/gu/cosf.c \
  src/libultra/gu/lookat.c \
  src/libultra/gu/lookathil.c \
  src/libultra/gu/sinf.c \
  src/libultra/gu/mtxutil.c \
  src/libultra/gu/mtxcatf.c \
  src/libultra/gu/mtxcatl.c \
  src/libultra/gu/perspective.c \
  src/libultra/gu/normalize.c \
  src/libultra/gu/scale.c \
  src/libultra/gu/translate.c \
  src/libultra/gu/usprite.c \
  src/libultra/gu/rotate.c

$(foreach f,$(SDK_GU_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_GU_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections --no-construct-floats -O2 -Iinclude -I.
$(foreach f,$(SDK_GU_TUS),build/$(f).o): FIXUPFLAGS := --sdk --no-pool-doubles
# rotate.c: the group's flags plus --pad-data16 -- its single static f32
# pi/180 sits at 0x801F43A0 and the original linker padded its section to the
# 16-byte boundary at 0x801F43B0 (same mechanism aisetnextbuf.c proved). This
# line must come AFTER the group assignment: target-specific variables take the
# later definition, and the group's bare --sdk --no-pool-doubles would otherwise
# win and shed the 12 pad bytes, shifting everything above main_data's split by
# 0xC -- which is exactly how the first landing attempt failed.
build/src/libultra/gu/rotate.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-data16
# lookathil.c: its five doubles end eight bytes short of perspective.c's run on
# the 16-byte line, and the zeros between are its trailing .align.
build/src/libultra/gu/lookathil.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16
build/src/libultra/gu/cosf.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16
build/src/libultra/gu/sinf.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16

# --- link + extract ----------------------------------------------------------
# The layout writes the gap rule out and places each piece of
# $(LINKER_DEBRIS) and of $(UNOWNED_BSS) behind the object it follows;
# --check then fails the link if a piece is missing or landed anywhere but the
# address in its name.
$(ELF): $(O_FILES) $(LIB_ARCHIVES) $(LDSCRIPT) $(SYM_SCRIPTS) tools/link_fill.py
	@mkdir -p $(dir $@)
	$(LD) $(LDFLAGS) -o $@ $(LIB_ARCHIVES)
	$(PYTHON) tools/link_fill.py --check $(MAP) --fill $(LINKER_DEBRIS) --fill $(UNOWNED_BSS) \
	  || { rm -f $@; exit 1; }

# The asset region begins inside the megabyte (ROM 0x1000-0x101000) the
# CIC-6102 boot code checksums, so the header's two CRC words are recomputed
# for whatever was linked. For an unedited build they come out as the ROM's.
$(TARGET): $(ELF) $(ASSET_TOOL_PY)
	$(OBJCOPY) -O binary --gap-fill 0x00 --pad-to 0x800000 $< $@
	$(ASSETS_TOOL) checksum $@ || { rm -f $@; exit 1; }

# --- verification ------------------------------------------------------------
# This is the contract of the whole project: the build must reproduce the ROM
# exactly. A non-zero exit here fails CI.
# The layout check is part of it (owner, 2026-12-10): linker_scripts/rom.ld is
# the link, glover.yaml is splat's input for the disassembly agents read, and
# the two must describe the same objects in the same order. Drift fails here.
verify: $(TARGET) $(SPLAT_LD)
	@$(PYTHON) tools/verify.py $(TARGET) --base $(BASEROM) --map $(MAP) --yaml glover.yaml
	@$(PYTHON) tools/layout_check.py --layout $(LDSCRIPT) --splat $(SPLAT_LD)
	@echo
	@$(PYTHON) tools/progress.py

# Fast path: hash only, no diff attribution. Useful in tight edit loops.
# Rebuild the C objects only (no link) and compare each with the digest of a
# verified build: notes/reconcile/objcheck.py. For header and declaration
# changes, which must not move a byte of any object.
objcheck: $(foreach f,$(C_FILES),build/$(f).o)
	@$(PYTHON) notes/reconcile/objcheck.py check

# After a glover.yaml change: does the layout still list the objects in the
# order the yaml (through splat's script, build/splat/glover.ld) does?
layout-check: $(SPLAT_LD)
	@$(PYTHON) tools/layout_check.py --layout $(LDSCRIPT) --splat $(SPLAT_LD)

# Compare the linked ELF's symbol table with a trusted build's: every symbol
# at the same address, .bss included, which `make verify` (ROM bytes) cannot
# see. make symcheck REF=path/to/old/glover.elf
symcheck: $(ELF)
	@test -n "$(REF)" || { echo "usage: make symcheck REF=path/to/trusted/glover.elf"; exit 2; }
	@$(PYTHON) tools/symcheck.py $(REF) $(ELF) --nm $(NM)

verify-quick: $(TARGET)
	@echo "$(BASEROM_SHA1)  $(TARGET)" | sha1sum -c - >/dev/null \
	  && printf '\033[32mOK\033[0m matches\n' \
	  || (printf "\033[31mMISMATCH\033[0m run 'make verify' for details\n"; exit 1)

progress:
	@$(PYTHON) tools/progress.py

# --- assets: tools/gloverassets/README.md --------------------------------------
# The build's own rules (variables: "the asset region" above).
$(ASSET_MANIFEST): | $(BASEROM)
	$(ASSETS_TOOL) extract --no-views $(BASEROM) $(ASSET_DUMP)

$(ASSETS_BIN) $(ASSETS_SYMS) &: $(ASSET_MANIFEST) FORCE
	@mkdir -p build
	@$(ASSETS_TOOL) pack $(ASSET_DUMP) -o $(ASSETS_BIN).new --syms $(ASSETS_SYMS).new \
	  --cache build/assets_cache > build/assets_pack.log || { cat build/assets_pack.log; exit 1; }
	@grep -v '^wrote ' build/assets_pack.log || true
	@for f in $(ASSETS_BIN) $(ASSETS_SYMS); do \
	  if cmp -s $$f.new $$f; then rm $$f.new; else mv $$f.new $$f; echo "packed $$f"; fi; done

FORCE:

$(IPL3): | $(BASEROM)
	@mkdir -p $(dir $@)
	dd if=$(BASEROM) of=$@.new bs=64 skip=1 count=63 status=none
	@echo "$(IPL3_SHA1)  $@.new" | sha1sum -c --quiet - || \
	  { echo "$(BASEROM) bytes 0x40-0x1000 are not the CIC-6102 IPL3 Glover (USA) has"; rm -f $@.new; exit 1; }
	mv $@.new $@

$(IPL3_O): $(IPL3)
	@mkdir -p $(dir $@)
	$(OBJCOPY) -I binary -O elf32-big -B mips $< $@

$(ASSETS_O): $(ASSETS_BIN)
	$(OBJCOPY) -I binary -O elf32-big -B mips $< $@

build/assets_check.ld: $(ASSETS_SYMS) linker_scripts/hardcoded_syms.txt $(LDSCRIPT) \
                       tools/asset_syms.py $(ASSET_TOOL_PY)
	$(PYTHON) tools/asset_syms.py $(ASSETS_SYMS) -o $@ \
	  --check linker_scripts/hardcoded_syms.txt $(LDSCRIPT)

# assets-extract dumps every asset to $(ASSET_DUMP)/ with the browsable views
# (open index.html there). It refuses to overwrite an existing dump, whose
# rom_files/ is what the ROM is built from: ASSETS_FORCE=1 to start over.
# assets-views regenerates the views from rom_files/ (after an edit, or for a
# dump the build extracted without them); assets-pack is the region alone;
# assets-verify proves the dump packs back to exactly the original ROM's.
assets-extract: $(BASEROM)
	@if [ -e $(ASSET_MANIFEST) ] && [ -z "$(ASSETS_FORCE)" ]; then \
	  echo "$(ASSET_DUMP)/ exists and the ROM is built from it; not overwriting." \
	       "ASSETS_FORCE=1 to re-extract (edits under rom_files/ are lost)," \
	       "or 'make assets-views' for the views only."; exit 1; fi
	$(ASSETS_TOOL) extract $(BASEROM) $(ASSET_DUMP)

assets-views: $(ASSET_MANIFEST)
	$(ASSETS_TOOL) views $(ASSET_DUMP) --rom $(BASEROM)

assets-pack: $(ASSETS_BIN)

assets-verify: $(ASSET_MANIFEST)
	$(ASSETS_TOOL) verify $(ASSET_DUMP) $(BASEROM)

check-tools:
	@command -v $(AS) >/dev/null || { echo "missing $(AS) - run: nix-shell"; exit 1; }
	@command -v $(LD) >/dev/null || { echo "missing $(LD) - run: nix-shell"; exit 1; }
	@echo "toolchain OK: $$($(AS) --version | head -1)"

clean:
	rm -rf build

distclean: clean
	rm -rf asm assets linker_scripts/$(BASENAME).ld \
	       linker_scripts/undefined_funcs_auto.txt \
	       linker_scripts/undefined_syms_auto.txt

# ---------------------------------------------------------------------------
# Behaviour tests (tools/demotest/, notes/DEMOTEST.md). A self-contained block,
# kept last so it rebases cleanly. A second check beside `make verify`: the
# built ROM runs in a headless emulator (libretro mupen64plus-next, angrylion
# RDP) through the game's recorded demos, and every few frames its framebuffer
# and RAM are compared with references recorded from baserom.z64 into
# demotest_ref/ (gitignored, derived from the ROM). The emulator core comes
# from nixpkgs (libretro.mupen64plus) unless DEMOTEST_CORE names one.
#   make demotest-ref      record the references (from baserom.z64; needs a matching build)
#   make demotest          every scenario against build/glover.z64
#   make demotest-quick    the quick subset
# DEMOTEST_ARGS passes options and scenario names (demotest.py --help).
.PHONY: demotest demotest-quick demotest-ref
DEMOTEST := $(PYTHON) tools/demotest/demotest.py

demotest: $(TARGET)
	$(DEMOTEST) test $(DEMOTEST_ARGS)

demotest-quick: $(TARGET)
	$(DEMOTEST) test --quick $(DEMOTEST_ARGS)

demotest-ref: $(TARGET)
	$(DEMOTEST) ref $(DEMOTEST_ARGS)
