# libultra: the N64 SDK library, the debug variant libultra_d.a that Glover
# linked (its objects call assert(); notes/SDK_REFERENCES.md). One archive, as
# in the SDK: the os, io, gu, libc and debug objects and, with them, the audio
# library (src/libaudio/) and the sprite library (src/sp/). The SDK shipped
# no separate libaudio.a or sprite archive -- its own libultra_d.a member list
# runs gu, os, debug, audio, sprite, io, libc -- and Glover's ROM shows the
# objects interleaved the way one archive's are (debug/assert.c among the
# audio objects, os/getthreadpri.c and four more os/ objects among the io
# ones). notes/LIBRARIES.md.
#
#   make -C lib/libultra     build build/lib/libultra_d.a alone
#   make libultra            the same, from the top level
#
# include/ is the public interface (PR/*.h, the libc headers, common.h, which
# the PR headers include for the basic types); the private headers (osint.h,
# piint.h, siint.h, viint.h, controller.h, guint.h, xstdio.h,
# synthInternals.h) sit beside the sources that use them.
#
# Included by the top-level Makefile (GLOVER_TOP); run on its own it hands the
# goal to the top level.

ifndef GLOVER_TOP
.PHONY: all clean
all:
	@$(MAKE) --no-print-directory -C ../.. libultra
clean:
	@$(MAKE) --no-print-directory -C ../.. clean-libultra
else

LIBULTRA_A    := build/lib/libultra_d.a
# The archive's members, in the ROM's order (.text, then the objects that
# have only data). C and hand-written assembly alike: a .s goes through the
# top level's build/lib/%.s.o rule (cpp, then GNU as at -O0).
LIBULTRA_SRCS := \
  lib/libultra/src/gu/sqrtf.s \
  lib/libultra/src/gu/cosf.c \
  lib/libultra/src/gu/lookat.c \
  lib/libultra/src/gu/lookathil.c \
  lib/libultra/src/gu/mtxutil.c \
  lib/libultra/src/gu/mtxcatf.c \
  lib/libultra/src/gu/mtxcatl.c \
  lib/libultra/src/gu/perspective.c \
  lib/libultra/src/gu/rotate.c \
  lib/libultra/src/gu/normalize.c \
  lib/libultra/src/gu/scale.c \
  lib/libultra/src/gu/sinf.c \
  lib/libultra/src/gu/translate.c \
  lib/libultra/src/gu/usprite.c \
  lib/libultra/src/os/getcount.s \
  lib/libultra/src/os/invaldcache.s \
  lib/libultra/src/os/parameters.s \
  lib/libultra/src/os/setintmask.s \
  lib/libultra/src/os/writebackdcache.s \
  lib/libultra/src/os/writebackdcacheall.s \
  lib/libultra/src/os/createmesgqueue.c \
  lib/libultra/src/os/createthread.c \
  lib/libultra/src/os/exceptasm.s \
  lib/libultra/src/os/interrupt.s \
  lib/libultra/src/os/destroythread.c \
  lib/libultra/src/os/gettime.c \
  lib/libultra/src/os/initialize.c \
  lib/libultra/src/os/getsr.s \
  lib/libultra/src/os/invalicache.s \
  lib/libultra/src/os/setfpccsr.s \
  lib/libultra/src/os/setsr.s \
  lib/libultra/src/os/maptlbrdb.s \
  lib/libultra/src/os/recvmesg.c \
  lib/libultra/src/os/sendmesg.c \
  lib/libultra/src/os/seteventmesg.c \
  lib/libultra/src/os/setthreadpri.c \
  lib/libultra/src/os/settimer.c \
  lib/libultra/src/os/startthread.c \
  lib/libultra/src/os/stopthread.c \
  lib/libultra/src/os/thread.c \
  lib/libultra/src/os/timerintr.c \
  lib/libultra/src/os/setcompare.s \
  lib/libultra/src/os/virtualtophysical.c \
  lib/libultra/src/os/probetlb.s \
  lib/libultra/src/libaudio/drvrnew.c \
  lib/libultra/src/libaudio/load.c \
  lib/libultra/src/libaudio/auxbus.c \
  lib/libultra/src/libaudio/env.c \
  lib/libultra/src/debug/assert.c \
  lib/libultra/src/libaudio/filter.c \
  lib/libultra/src/libaudio/mainbus.c \
  lib/libultra/src/libaudio/resample.c \
  lib/libultra/src/libaudio/reverb.c \
  lib/libultra/src/libaudio/save.c \
  lib/libultra/src/libaudio/sl.c \
  lib/libultra/src/libaudio/heapinit.c \
  lib/libultra/src/libaudio/heapalloc.c \
  lib/libultra/src/libaudio/copy.c \
  lib/libultra/src/libaudio/synthesizer.c \
  lib/libultra/src/libaudio/synaddplayer.c \
  lib/libultra/src/libaudio/synallocvoice.c \
  lib/libultra/src/libaudio/synstopvoice.c \
  lib/libultra/src/libaudio/synstartvoice.c \
  lib/libultra/src/libaudio/synsetpitch.c \
  lib/libultra/src/libaudio/synsetvol.c \
  lib/libultra/src/libaudio/synsetfxmix.c \
  lib/libultra/src/libaudio/synsetpan.c \
  lib/libultra/src/libaudio/synallocfx.c \
  lib/libultra/src/sp/color.c \
  lib/libultra/src/sp/clearattribute.c \
  lib/libultra/src/sp/spscale.c \
  lib/libultra/src/sp/sprite.c \
  lib/libultra/src/io/aigetlen.c \
  lib/libultra/src/io/aisetfreq.c \
  lib/libultra/src/io/aisetnextbuf.c \
  lib/libultra/src/io/ai.c \
  lib/libultra/src/io/sptask.c \
  lib/libultra/src/io/sp.c \
  lib/libultra/src/io/spsetstat.c \
  lib/libultra/src/io/spsetpc.c \
  lib/libultra/src/io/sprawdma.c \
  lib/libultra/src/io/sptaskyield.c \
  lib/libultra/src/io/sptaskyielded.c \
  lib/libultra/src/io/spgetstat.c \
  lib/libultra/src/io/vigetcurrframebuf.c \
  lib/libultra/src/io/vi.c \
  lib/libultra/src/io/vigetnextframebuf.c \
  lib/libultra/src/io/vimgr.c \
  lib/libultra/src/os/getthreadpri.c \
  lib/libultra/src/io/vigetcurrcontext.c \
  lib/libultra/src/io/visetevent.c \
  lib/libultra/src/io/visetmode.c \
  lib/libultra/src/io/visetspecial.c \
  lib/libultra/src/io/visetyscale.c \
  lib/libultra/src/io/viswapbuf.c \
  lib/libultra/src/io/viswapcontext.c \
  lib/libultra/src/io/viblack.c \
  lib/libultra/src/io/sirawread.c \
  lib/libultra/src/io/si.c \
  lib/libultra/src/io/sirawwrite.c \
  lib/libultra/src/io/contreaddata.c \
  lib/libultra/src/io/sirawdma.c \
  lib/libultra/src/io/siacs.c \
  lib/libultra/src/io/controller.c \
  lib/libultra/src/io/conteepprobe.c \
  lib/libultra/src/io/conteepwrite.c \
  lib/libultra/src/io/conteepread.c \
  lib/libultra/src/io/conteeplongwrite.c \
  lib/libultra/src/io/conteeplongread.c \
  lib/libultra/src/io/pirawread.c \
  lib/libultra/src/io/pimgr.c \
  lib/libultra/src/io/pirawdma.c \
  lib/libultra/src/io/epirawdma.c \
  lib/libultra/src/io/epidma.c \
  lib/libultra/src/os/jammesg.c \
  lib/libultra/src/io/pigetcmdq.c \
  lib/libultra/src/io/cartrominit.c \
  lib/libultra/src/io/leodiskinit.c \
  lib/libultra/src/io/leointerrupt.c \
  lib/libultra/src/io/driverominit.c \
  lib/libultra/src/io/devmgr.c \
  lib/libultra/src/os/resetglobalintmask.c \
  lib/libultra/src/os/setglobalintmask.c \
  lib/libultra/src/os/yieldthread.c \
  lib/libultra/src/io/epirawread.c \
  lib/libultra/src/io/epirawwrite.c \
  lib/libultra/src/io/piacs.c \
  lib/libultra/src/io/pidma.c \
  lib/libultra/src/libc/bcopy.s \
  lib/libultra/src/libc/bzero.s \
  lib/libultra/src/libc/string.c \
  lib/libultra/src/libc/sprintf.c \
  lib/libultra/src/libc/xprintf.c \
  lib/libultra/src/libc/xlitob.c \
  lib/libultra/src/libc/ldiv.c \
  lib/libultra/src/libc/xldtob.c \
  lib/libultra/src/io/vitbl.c \
  lib/libultra/src/io/vimodentsclan1.c \
  lib/libultra/src/io/vimodepallan1.c \
  lib/libultra/src/io/vimodempallan1.c \
  lib/libultra/src/os/kdebugserver.c \
  lib/libultra/src/gu/libm_vals.s
LIBULTRA_OBJS := $(LIBULTRA_SRCS:%=build/%.o)

$(LIBULTRA_OBJS): INCLUDES := -Ilib/libultra/include

# These five switch the file name back, after an assert's `#line N "env.c"`,
# to their stripped copy's path as it was before the move
# (`#line 63 "build/src/libaudio/env.stripped.c"`); the stripped copy has to
# be at that path or gas refuses the second name in its file slot 1. The
# source text is not changed on feat/libsplit (notes/LIBRARIES.md).
build/lib/libultra/src/libaudio/env.c.o:         STRIPPED := build/src/libaudio/env.stripped.c
build/lib/libultra/src/libaudio/reverb.c.o:      STRIPPED := build/src/libaudio/reverb.stripped.c
build/lib/libultra/src/libaudio/save.c.o:        STRIPPED := build/src/libaudio/save.stripped.c
build/lib/libultra/src/libaudio/synthesizer.c.o: STRIPPED := build/src/libaudio/synthesizer.stripped.c
build/lib/libultra/src/sp/sprite.c.o:            STRIPPED := build/src/sp/sprite.stripped.c

# --- per-object flags --------------------------------------------------------
# Target-specific, so the LATER of two assignments to one object wins: the
# order below is load-bearing (see rotate.c).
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
build/lib/libultra/src/sp/sprite.c.o: CC1FLAGS  := -O2 -G0 -quiet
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
build/lib/libultra/src/sp/sprite.c.o: ASFLAGS_C := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2
# sprite.c now carries its own .rodata: spDraw's pooled "EX\0" + "sprite.c\0"
# (13 bytes). --pad-rodata16 supplies the three trailing pad bytes to close the
# 16-byte subsegment at 0x8010C660, the same machinery devmgr/sirawdma use.
# --hilo-pad too: the SDK assembler's MIPS-I HI/LO hazard padding (nop at a $L label
# directly above a mult/div; nop window ahead of a noreorder block after mflo) -- rule 9
build/lib/libultra/src/sp/sprite.c.o: FIXUPFLAGS := --sdk --pad-rodata16 --hilo-pad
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
  lib/libultra/src/sp/color.c \
  lib/libultra/src/sp/clearattribute.c \
  lib/libultra/src/sp/spscale.c

$(foreach f,$(SDK_SP_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_SP_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2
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
build/lib/libultra/src/io/sprawdma.c.o:   CC1FLAGS  := -O2 -G0 -quiet
build/lib/libultra/src/io/sprawdma.c.o:   ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/io/sirawread.c.o:  CC1FLAGS  := -O2 -G0 -quiet
build/lib/libultra/src/io/sirawread.c.o:  ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/io/sirawwrite.c.o: CC1FLAGS  := -O2 -G0 -quiet
build/lib/libultra/src/io/sirawwrite.c.o: ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/io/pirawread.c.o:  CC1FLAGS  := -O2 -G0 -quiet
build/lib/libultra/src/io/pirawread.c.o:  ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2
# devmgr.c: -G0 for the same reason; --pad-rodata16 because its .rodata run is
# the seven-entry jump table (28 bytes) and the fourth byte of the pad to the
# next object's 16-aligned run is inside the range it now owns (0x8010C70C).
build/lib/libultra/src/io/devmgr.c.o:     CC1FLAGS  := -O2 -G0 -quiet
build/lib/libultra/src/io/devmgr.c.o:     ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/io/devmgr.c.o:     FIXUPFLAGS := --pad-rodata16
build/lib/libultra/src/io/sirawdma.c.o:   CC1FLAGS  := -O2 -G0 -quiet
build/lib/libultra/src/io/sirawdma.c.o:   ASFLAGS_C := -EB -march=vr4300 -mabi=32 -no-pad-sections -O2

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
  lib/libultra/src/io/aigetlen.c \
  lib/libultra/src/io/aisetfreq.c \
  lib/libultra/src/io/aisetnextbuf.c \
  lib/libultra/src/io/ai.c \
  lib/libultra/src/io/sptask.c \
  lib/libultra/src/io/sp.c \
  lib/libultra/src/io/spsetstat.c \
  lib/libultra/src/io/spsetpc.c \
  lib/libultra/src/io/sptaskyield.c \
  lib/libultra/src/io/spgetstat.c \
  lib/libultra/src/io/vigetcurrframebuf.c \
  lib/libultra/src/io/vi.c \
  lib/libultra/src/io/vigetnextframebuf.c \
  lib/libultra/src/io/vimgr.c \
  lib/libultra/src/io/vitbl.c \
  lib/libultra/src/io/vimodentsclan1.c \
  lib/libultra/src/io/vimodepallan1.c \
  lib/libultra/src/io/vimodempallan1.c \
  lib/libultra/src/io/vigetcurrcontext.c \
  lib/libultra/src/io/visetevent.c \
  lib/libultra/src/io/visetmode.c \
  lib/libultra/src/io/visetspecial.c \
  lib/libultra/src/io/visetyscale.c \
  lib/libultra/src/io/viswapbuf.c \
  lib/libultra/src/io/viswapcontext.c \
  lib/libultra/src/io/viblack.c \
  lib/libultra/src/io/si.c \
  lib/libultra/src/io/contreaddata.c \
  lib/libultra/src/io/controller.c \
  lib/libultra/src/io/pirawdma.c \
  lib/libultra/src/io/pimgr.c \
  lib/libultra/src/io/epidma.c lib/libultra/src/io/pidma.c \
  lib/libultra/src/io/pigetcmdq.c \
  lib/libultra/src/io/cartrominit.c \
  lib/libultra/src/io/leodiskinit.c \
  lib/libultra/src/io/leointerrupt.c \
  lib/libultra/src/io/driverominit.c \
  lib/libultra/src/io/siacs.c \
  lib/libultra/src/io/piacs.c \
  lib/libultra/src/io/epirawdma.c \
  lib/libultra/src/io/epirawwrite.c \
  lib/libultra/src/io/epirawread.c \
  lib/libultra/src/io/conteepprobe.c \
  lib/libultra/src/io/conteepwrite.c \
  lib/libultra/src/io/conteepread.c \
  lib/libultra/src/io/conteeplongwrite.c \
  lib/libultra/src/io/conteeplongread.c \
  lib/libultra/src/os/getthreadpri.c \
  lib/libultra/src/os/virtualtophysical.c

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
  lib/libultra/src/libc/string.c \
  lib/libultra/src/libc/sprintf.c \
  lib/libultra/src/libc/ldiv.c \
  lib/libultra/src/libc/xprintf.c \
  lib/libultra/src/libc/xlitob.c \
  lib/libultra/src/libc/xldtob.c

$(foreach f,$(SDK_LIBC_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_LIBC_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2
$(foreach f,$(SDK_LIBC_TUS),build/$(f).o): FIXUPFLAGS := --sdk

# xlitob.c owns .data (its two digit strings) and its run ends eleven bytes
# short of the next object's 16-byte boundary. Those bytes can only come from a
# trailing alignment directive in this object's own .data, because an
# alignment directive is content and survives the output section's SUBALIGN(1)
# where a section attribute does not -- the same reason io/aisetnextbuf.c needs
# it. xprintf.c is now in the same book for the same reason (spaces/zeroes at
# 0x801F5600, 72 content bytes padded to the boundary at 0x801F5650), and
# xldtob.c gained it at its 2026-10-30 landing with --no-pool-doubles.
build/lib/libultra/src/libc/xlitob.c.o: FIXUPFLAGS := --sdk --pad-data16
build/lib/libultra/src/libc/xprintf.c.o: FIXUPFLAGS := --sdk --pad-data16

$(foreach f,$(SDK_IO_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_IO_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2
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
build/lib/libultra/src/libaudio/env.c.o:         CC1FLAGS   := -O2 -G0 -quiet
build/lib/libultra/src/libaudio/env.c.o:         ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/libaudio/env.c.o:         FIXUPFLAGS := --sdk
build/lib/libultra/src/libaudio/reverb.c.o:      CC1FLAGS   := -O2 -G0 -quiet
build/lib/libultra/src/libaudio/reverb.c.o:      ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/libaudio/reverb.c.o:      FIXUPFLAGS := --sdk
build/lib/libultra/src/libaudio/save.c.o:        CC1FLAGS   := -O2 -G0 -quiet
build/lib/libultra/src/libaudio/save.c.o:        ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/libaudio/save.c.o:        FIXUPFLAGS := --sdk
build/lib/libultra/src/libaudio/synthesizer.c.o: CC1FLAGS   := -O2 -G0 -quiet
build/lib/libultra/src/libaudio/synthesizer.c.o: ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2
# --pad-rodata16: cc1's pool is 0x32 bytes and the original object's run is
# 0x40, fourteen zero bytes of padding to the 16-byte line (was a GLOBAL_ASM
# blob in the .c).
build/lib/libultra/src/libaudio/synthesizer.c.o: FIXUPFLAGS := --sdk --pad-rodata16
# The rest of libaudio, carved out of 0x801C7EB0-0x801CBF70. Identical regime
# to the four above; listed as a variable because there are a dozen of them.
SDK_LIBAUDIO_TUS := \
	lib/libultra/src/libaudio/auxbus.c \
	lib/libultra/src/libaudio/drvrnew.c \
	lib/libultra/src/libaudio/filter.c \
	lib/libultra/src/libaudio/heapalloc.c \
	lib/libultra/src/libaudio/heapinit.c \
	lib/libultra/src/libaudio/load.c \
	lib/libultra/src/libaudio/mainbus.c \
	lib/libultra/src/libaudio/resample.c \
	lib/libultra/src/libaudio/sl.c \
	lib/libultra/src/libaudio/synaddplayer.c \
	lib/libultra/src/libaudio/synallocvoice.c \
	lib/libultra/src/libaudio/synallocfx.c \
	lib/libultra/src/libaudio/synsetfxmix.c \
	lib/libultra/src/libaudio/synsetpan.c \
	lib/libultra/src/libaudio/synsetpitch.c \
	lib/libultra/src/libaudio/synsetvol.c \
	lib/libultra/src/libaudio/synstartvoice.c \
	lib/libultra/src/libaudio/synstopvoice.c
$(foreach f,$(SDK_LIBAUDIO_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_LIBAUDIO_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 --no-construct-floats -mabi=32 -no-pad-sections -O2
$(foreach f,$(SDK_LIBAUDIO_TUS),build/$(f).o): FIXUPFLAGS := --sdk
# drvrnew.c owns a .rodata run (two per-function pools and alFxNew's jump
# table) that ends eight bytes short of env.c's 16-byte line; the trailing
# .align 4 supplies them. Must follow the SDK_LIBAUDIO_TUS line it overrides.
build/lib/libultra/src/libaudio/drvrnew.c.o: FIXUPFLAGS := --sdk --pad-rodata16
# The assert handler at 0x801CA030, which every asserting SDK object calls. It
# is two words and holds no constants, so it needs the --sdk assembler regime
# but not --no-construct-floats.
build/lib/libultra/src/debug/assert.c.o: CC1FLAGS   := -O2 -G0 -quiet
build/lib/libultra/src/debug/assert.c.o: ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2
build/lib/libultra/src/debug/assert.c.o: FIXUPFLAGS := --sdk
# The os/ kernel layer, vram 0x801C62B0-0x801C7D8C. Same build as the io
# objects above and for the same reason: these went through the SDK's
# assembler, so -march=mips2 -G 0 plus fixup_asm --sdk. Most of the os block is
# hand-written assembly in the SDK and is carved as asm subsegments instead;
# only the genuinely compiled objects appear here.
SDK_OS_TUS := \
  lib/libultra/src/os/createmesgqueue.c \
  lib/libultra/src/os/gettime.c \
  lib/libultra/src/os/thread.c \
  lib/libultra/src/os/resetglobalintmask.c \
  lib/libultra/src/os/setglobalintmask.c \
  lib/libultra/src/os/yieldthread.c \
  lib/libultra/src/os/seteventmesg.c \
  lib/libultra/src/os/settimer.c \
  lib/libultra/src/os/stopthread.c \
  lib/libultra/src/os/destroythread.c \
  lib/libultra/src/os/setthreadpri.c \
  lib/libultra/src/os/sendmesg.c \
  lib/libultra/src/os/recvmesg.c \
  lib/libultra/src/os/createthread.c \
  lib/libultra/src/os/timerintr.c \
  lib/libultra/src/os/jammesg.c \
  lib/libultra/src/os/startthread.c \
  lib/libultra/src/os/initialize.c \
  lib/libultra/src/os/kdebugserver.c

$(foreach f,$(SDK_IO_TUS) $(SDK_OS_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_IO_TUS) $(SDK_OS_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections -O2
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
build/lib/libultra/src/io/aisetnextbuf.c.o: FIXUPFLAGS := --sdk --pad-data16
build/lib/libultra/src/io/sirawdma.c.o:     FIXUPFLAGS := --pad-rodata16
#   sprawdma.c      .rodata is the fifteen bytes of its assert pair; it used to
#                   carry viswapcontext.c's constant as a blob just to get the
#                   sixteenth byte out of spimdisasm's .align.
#   viswapcontext.c .rodata is the 8-byte 2^32 its u32-to-float conversion
#                   pools, and the run to sirawread.c's pool is sixteen.
build/lib/libultra/src/io/sprawdma.c.o:      FIXUPFLAGS := --pad-rodata16
# xldtob.c: fixup's inline .rdata pool is WRONG for this TU. fixup writes the
# pool mid-stream (.rdata/.align/.word/.text) and GNU as emits a hazard nop
# across the section switch -- in _Ldtob, li.d $f22,1e8 follows two
# mtc1 $0,$f24/$f25 and gains a nop the ROM does not have. So this TU takes
# the ASSEMBLER's pooling route instead. The choice was genuinely open here
# (_Ldunscale is byte-exact and has no FP constants) and is settled by
# measurement. See MATCHING_GUIDE: the claim that the two routes leave .text
# identical was wrong.
build/lib/libultra/src/libc/xldtob.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16
build/lib/libultra/src/libc/xldtob.c.o: ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections --no-construct-floats -O2
build/lib/libultra/src/io/viswapcontext.c.o: FIXUPFLAGS := --sdk --pad-rodata16
# The SDK objects whose .data was cut out of the blobs on feat/data-sdk
# (notes/SDK_DATA.md). Each object's .data ends short of the 16-byte line where
# the next object's starts, and the zero bytes between are the original
# linker's alignment, emitted from the object as aisetnextbuf.c's are.
SDK_DATA16_TUS := \
  lib/libultra/src/os/initialize.c \
  lib/libultra/src/os/thread.c \
  lib/libultra/src/os/timerintr.c \
  lib/libultra/src/libaudio/reverb.c \
  lib/libultra/src/libaudio/sl.c \
  lib/libultra/src/io/vimgr.c \
  lib/libultra/src/io/siacs.c \
  lib/libultra/src/io/controller.c \
  lib/libultra/src/io/pimgr.c \
  lib/libultra/src/io/piacs.c \
  lib/libultra/src/io/vi.c
$(foreach f,$(SDK_DATA16_TUS),build/$(f).o): FIXUPFLAGS := --sdk --pad-data16
# Objects whose commons are allocated in line order (see SDK_COMM_IN_ORDER).
build/lib/libultra/src/os/timerintr.c.o: SDK_COMM_IN_ORDER := 1
build/lib/libultra/src/io/controller.c.o: SDK_COMM_IN_ORDER := 1
build/lib/libultra/src/io/leodiskinit.c.o: SDK_COMM_IN_ORDER := 1
# The same for .rodata: each pool ends short of the next object's 16-byte line
# and the zeros between are the object's trailing .align, not a blob.
build/lib/libultra/src/io/aisetfreq.c.o: FIXUPFLAGS := --sdk --pad-rodata16
build/lib/libultra/src/libaudio/resample.c.o: FIXUPFLAGS := --sdk --pad-rodata16
build/lib/libultra/src/sp/sprite.c.o: FIXUPFLAGS := --sdk --pad-rodata16 --pad-data16 --hilo-pad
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
  lib/libultra/src/gu/cosf.c \
  lib/libultra/src/gu/lookat.c \
  lib/libultra/src/gu/lookathil.c \
  lib/libultra/src/gu/sinf.c \
  lib/libultra/src/gu/mtxutil.c \
  lib/libultra/src/gu/mtxcatf.c \
  lib/libultra/src/gu/mtxcatl.c \
  lib/libultra/src/gu/perspective.c \
  lib/libultra/src/gu/normalize.c \
  lib/libultra/src/gu/scale.c \
  lib/libultra/src/gu/translate.c \
  lib/libultra/src/gu/usprite.c \
  lib/libultra/src/gu/rotate.c

$(foreach f,$(SDK_GU_TUS),build/$(f).o): CC1FLAGS   := -O2 -G0 -quiet
$(foreach f,$(SDK_GU_TUS),build/$(f).o): ASFLAGS_C  := -EB -march=mips2 -G 0 -mabi=32 -no-pad-sections --no-construct-floats -O2
$(foreach f,$(SDK_GU_TUS),build/$(f).o): FIXUPFLAGS := --sdk --no-pool-doubles
# rotate.c: the group's flags plus --pad-data16 -- its single static f32
# pi/180 sits at 0x801F43A0 and the original linker padded its section to the
# 16-byte boundary at 0x801F43B0 (same mechanism aisetnextbuf.c proved). This
# line must come AFTER the group assignment: target-specific variables take the
# later definition, and the group's bare --sdk --no-pool-doubles would otherwise
# win and shed the 12 pad bytes, shifting everything above main_data's split by
# 0xC -- which is exactly how the first landing attempt failed.
build/lib/libultra/src/gu/rotate.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-data16
# lookathil.c: its five doubles end eight bytes short of perspective.c's run on
# the 16-byte line, and the zeros between are its trailing .align.
build/lib/libultra/src/gu/lookathil.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16
build/lib/libultra/src/gu/cosf.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16
build/lib/libultra/src/gu/sinf.c.o: FIXUPFLAGS := --sdk --no-pool-doubles --pad-rodata16

$(LIBULTRA_A): $(LIBULTRA_OBJS)
	$(ARCHIVE)

.PHONY: libultra clean-libultra
libultra: $(LIBULTRA_A)
clean-libultra:
	rm -rf $(LIBULTRA_A) $(LIBULTRA_A:.a=.members) build/lib/libultra

LIB_ARCHIVES += $(LIBULTRA_A)

endif
