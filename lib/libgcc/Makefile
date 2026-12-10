# libgcc: GCC's runtime support, here the four 64-bit division routines the
# compiler calls for `long long` / and % (__divdi3, __udivdi3, __udivmoddi4,
# __umoddi3). libgcc.a was a prebuilt archive the game linked like the SDK's;
# libgcc builds one function per object, which is why the ROM has a seam
# between every one of them (lib/libgcc/src/udivdi3.c).
#
#   make -C lib/libgcc       build build/lib/libgcc.a alone
#   make libgcc              the same, from the top level
#
# This file is included by the top-level Makefile (which sets GLOVER_TOP), so
# the whole tree is one make graph; run on its own it hands the goal to the
# top level. notes/LIBRARIES.md.

ifndef GLOVER_TOP
.PHONY: all clean
all:
	@$(MAKE) --no-print-directory -C ../.. libgcc
clean:
	@$(MAKE) --no-print-directory -C ../.. clean-libgcc
else

LIBGCC_A    := build/lib/libgcc.a
# In the ROM's order, which is the archive's member order.
LIBGCC_SRCS := \
  lib/libgcc/src/divdi3.c \
  lib/libgcc/src/udivdi3.c \
  lib/libgcc/src/udivmoddi4.c \
  lib/libgcc/src/umoddi3.c
LIBGCC_OBJS := $(LIBGCC_SRCS:%=build/%.o)

# The four include nothing.
$(LIBGCC_OBJS): INCLUDES   :=
$(LIBGCC_OBJS): CC1FLAGS   := -O2 -G0 -quiet
# The assembler level differs from the SDK's and that difference is measured,
# not assumed: __udivdi3's epilogue in the ROM is "lw $ra / addiu $sp / jr $ra
# / nop", the stack adjustment ahead of the jump and the delay slot empty. as
# -O2 fills that slot and makes the function seven instructions instead of
# eight; at -O1 it is byte-exact. __umoddi3's epilogue has the same empty
# slot, and __udivmoddi4 is 399/399 at -O1. __divdi3 takes the same settings.
# Consistent with a prebuilt libgcc.a assembled separately from the SDK's
# libraries.
$(LIBGCC_OBJS): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O1
$(LIBGCC_OBJS): FIXUPFLAGS := --sdk

$(LIBGCC_A): $(LIBGCC_OBJS)
	$(ARCHIVE)

.PHONY: libgcc clean-libgcc
libgcc: $(LIBGCC_A)
clean-libgcc:
	rm -rf $(LIBGCC_A) $(LIBGCC_A:.a=.members) build/lib/libgcc

LIB_ARCHIVES += $(LIBGCC_A)

endif
