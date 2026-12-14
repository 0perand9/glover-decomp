# ucode: the RSP microcode linked into the game (notes/MICROCODE.md): the
# boot microcode rspboot, Nintendo's F3DEX 1.21 graphics microcode in its
# FIFO variant (gspF3DEX_fifo), the SDK's sprite microcode (gspSprite2D,
# "RSP SW Version: 2.0H") and the audio microcode (aspMain). The SDK shipped
# microcode as linkable objects (rspboot.o, gspF3DEX.fifo.o, aspMain.o in
# /usr/lib/PR), named on the link line, not as an archive; so does this
# component: build/lib/ucode/<name>.o, which the layout names as files.
#
#   make -C lib/ucode        build the four objects alone
#   make ucode               the same, from the top level
#
# Included by the top-level Makefile (GLOVER_TOP); run on its own it hands the
# goal to the top level. notes/LIBRARIES.md.

ifndef GLOVER_TOP
.PHONY: all clean
all:
	@$(MAKE) --no-print-directory -C ../.. ucode
clean:
	@$(MAKE) --no-print-directory -C ../.. clean-ucode
else

# armips from PATH, or the one `make setup` builds when there is none.
ARMIPS     ?= $(firstword $(wildcard tools/bin/armips) armips)
UCODE_DIR  := build/lib/ucode
UCODE      := rspboot gspF3DEX_fifo gspSprite2D aspMain
UCODE_OBJS := $(UCODE:%=$(UCODE_DIR)/%.o)

# Each src/<name>.s is armips source for one microcode, which writes its
# IMEM text and DMEM data as two raw images (the source opens TEXT_BIN and
# DATA_BIN; rspboot has no data and writes an empty one).
$(UCODE_DIR)/%.text.bin $(UCODE_DIR)/%.data.bin: lib/ucode/src/%.s
	@mkdir -p $(UCODE_DIR)
	$(ARMIPS) -strequ TEXT_BIN $(UCODE_DIR)/$*.text.bin \
	          -strequ DATA_BIN $(UCODE_DIR)/$*.data.bin $<

# A two-section wrapper turns the images into <name>.o, whose .text and .data
# the layout places (text at 0x8011C720 / 0x801BC710 up, data at 0x801F2640
# up). It defines the SDK's names for the extents, <name>TextStart/TextEnd
# and <name>DataStart/DataEnd, which the OSTask setups in the C reference.
$(UCODE_DIR)/%.o: $(UCODE_DIR)/%.text.bin $(UCODE_DIR)/%.data.bin
	{ printf '%s\n' '.section .text' '.globl $*TextStart' '$*TextStart:' \
	    '.incbin "$(UCODE_DIR)/$*.text.bin"' '.globl $*TextEnd' '$*TextEnd:'; \
	  if [ -s $(UCODE_DIR)/$*.data.bin ]; then printf '%s\n' '.section .data' \
	    '.globl $*DataStart' '$*DataStart:' '.incbin "$(UCODE_DIR)/$*.data.bin"' \
	    '.globl $*DataEnd' '$*DataEnd:'; fi; } | $(AS) $(ASFLAGS) -o $@ -

.PHONY: ucode clean-ucode
ucode: $(UCODE_OBJS)
clean-ucode:
	rm -rf $(UCODE_DIR)

endif
