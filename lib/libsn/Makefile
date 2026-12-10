# libsn: SN Systems' library, linked into the game from SN's development
# kit: the PC file-server client and debugger stub (src/libsn.c, the PC*
# file calls, snInit, snCommandLoop), its hand-written half (src/exception.s:
# the exception vectors, the debugger entry, the sn_* register routines
# libsn.c calls) and the host memory map its debugger checks requests
# against (src/memmap.c, text-less; owner, 2026-12-10). The debris SN's *linker* left between
# objects is not here: that is output of the link and belongs to the ROM
# (src/linker_debris.s). notes/matching/libsn.md for the extent and evidence.
#
#   make -C lib/libsn        build build/lib/libsn.a alone
#   make libsn               the same, from the top level
#
# Included by the top-level Makefile (GLOVER_TOP); run on its own it hands the
# goal to the top level. notes/LIBRARIES.md.

ifndef GLOVER_TOP
.PHONY: all clean
all:
	@$(MAKE) --no-print-directory -C ../.. libsn
clean:
	@$(MAKE) --no-print-directory -C ../.. clean-libsn
else

LIBSN_A    := build/lib/libsn.a
LIBSN_SRCS := \
  lib/libsn/src/libsn.c \
  lib/libsn/src/exception.s \
  lib/libsn/src/memmap.c
LIBSN_OBJS := $(LIBSN_SRCS:%=build/%.o)

# Its public header and libultra's (common.h); memmap.h is private, beside
# the sources. No game header.
$(LIBSN_OBJS): INCLUDES := -Ilib/libsn/include -Ilib/libultra/include

# libsn.c, [0x8010C920, 0x8010D860) -- the compiled half of what was
# asm/main.s (notes/FUNCTION_REGIONS.md). -O2, measured: no
# `addu $fp,$sp,$zero` in the range, s-registers held across calls. The
# assembler at -O1 like the game's own objects: the same toolchain.
build/lib/libsn/src/libsn.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/lib/libsn/src/libsn.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O1
# memmap.c: data only. -G0 so its definition does not go to .sdata, and -G 0
# for gas; the level changes no data.
build/lib/libsn/src/memmap.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/lib/libsn/src/memmap.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -G 0 -no-pad-sections -O2

$(LIBSN_A): $(LIBSN_OBJS)
	$(ARCHIVE)

.PHONY: libsn clean-libsn
libsn: $(LIBSN_A)
clean-libsn:
	rm -rf $(LIBSN_A) $(LIBSN_A:.a=.members) build/lib/libsn

LIB_ARCHIVES += $(LIBSN_A)

endif
