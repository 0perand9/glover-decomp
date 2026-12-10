# audiodrv: the game's audio driver -- the music sequencer, the audio
# manager and the synthesizer/effects setup at [0x801BF800, 0x801C4030) --
# which was not compiled by the game's cc1 but by SGI's IDO (owner's ruling of
# 2026-12-09; notes/FUNCTION_REGIONS.md for how the ROM shows it,
# notes/IDO_AUDIO.md for everything below). The ROM names neither the files
# nor a library; the archive's name, libaudiodrv.a, is ours.
#
#   make -C lib/audiodrv     build build/lib/libaudiodrv.a alone
#   make audiodrv            the same, from the top level
#
# Included by the top-level Makefile (GLOVER_TOP); run on its own it hands the
# goal to the top level. notes/LIBRARIES.md.

ifndef GLOVER_TOP
.PHONY: all clean
all:
	@$(MAKE) --no-print-directory -C ../.. audiodrv
clean:
	@$(MAKE) --no-print-directory -C ../.. clean-audiodrv
else

AUDIODRV_A    := build/lib/libaudiodrv.a
# In the ROM's order, which is the archive's member order.
AUDIODRV_SRCS := \
  lib/audiodrv/src/sequencer.c \
  lib/audiodrv/src/audiomgr.c \
  lib/audiodrv/src/synth.c
AUDIODRV_OBJS := $(AUDIODRV_SRCS:%=build/%.o)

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
#
# Headers: the public sequencer.h (include/), the private synth.h and
# audiomgr.h beside the sources (named explicitly: asm-processor compiles a
# copy of the source elsewhere, so "beside the source" does not resolve by
# itself), libultra's public headers, and libultra's PRIVATE
# libaudio/synthInternals.h, which every one of the three (and synth.h and
# audiomgr.h) includes by that path: the driver builds and drives the
# synthesizer's internal records, which the public PR/libaudio.h does not
# declare. A real dependency of the original code on libultra's internals,
# accepted as such by the owner (2026-12-10; notes/LIBRARIES.md,
# "Cross-component includes"); hence -Ilib/libultra/src here and nowhere
# else.
IDO_CC          := tools/ido/cc
AUDIODRV_IFLAGS := -Ilib/audiodrv/include -Ilib/audiodrv/src -Ilib/libultra/include -Ilib/libultra/src
IDO_CFLAGS      := -c -non_shared -G 0 -Xcpluscomm -Wab,-r4300_mul -mips2 -O2 $(AUDIODRV_IFLAGS)
IDO_ASFLAGS     := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections $(ASMACROS)

$(AUDIODRV_OBJS): build/%.c.o: %.c tools/asm-processor/build.py tools/asm-processor/asm_processor.py tools/asm-processor/prelude.inc
	@mkdir -p $(dir $@)
	$(PYTHON) tools/asm-processor/build.py --asm-prelude tools/asm-processor/prelude.inc \
	  $(IDO_CC) -- $(AS) $(IDO_ASFLAGS) -- $(IDO_CFLAGS) -o $@ $<
	@# Header dependencies, from IDO's preprocessor (cc -M) on the real
	@# source; asm-processor writes its own .asmproc.d for the .s files.
	@$(IDO_CC) -M $(AUDIODRV_IFLAGS) -I$(dir $<) $< 2>/dev/null \
	  | sed 's|^[^:]*:|$@:|' > build/$*.d || rm -f build/$*.d
-include $(AUDIODRV_OBJS:.o=.asmproc.d)

$(AUDIODRV_A): $(AUDIODRV_OBJS)
	$(ARCHIVE)

.PHONY: audiodrv clean-audiodrv
audiodrv: $(AUDIODRV_A)
clean-audiodrv:
	rm -rf $(AUDIODRV_A) $(AUDIODRV_A:.a=.members) build/lib/audiodrv

LIB_ARCHIVES += $(AUDIODRV_A)

endif
