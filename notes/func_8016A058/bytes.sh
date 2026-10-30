# bytes.sh -- link the candidate AT ITS REAL VRAM and compare words EXACTLY.
# No masking of any kind: registers, frame layout, %hi/%lo and branch targets
# all count. This is the only measurement that predicts `make verify`.
set -e
M=$(cd "$(dirname "$0")" && pwd)
TD=$(mktemp -d)
cpp -nostdinc -Iinclude -I. -I$M $M/func_8016A058.c -o $TD/x.i
tools/sn272/cc1-sn0001 $TD/x.i -o $TD/x.s -O2 -G0 -quiet 2>/dev/null
${PYTHON:-python3} tools/fixup_asm.py $TD/x.s $TD/y.s
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o $TD/y.o $TD/y.s 2>/dev/null
mips-unknown-linux-gnu-nm -u $TD/y.o | awk '{print $NF}' | sort -u \
  | grep -E '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' \
  | sed -E 's/^(.*_)([0-9A-Fa-f]{8})(f?)$/\1\2\3 = 0x\2;/' > $TD/syms.ld
mips-unknown-linux-gnu-nm -u $TD/y.o | awk '{print $NF}' | sort -u \
  | grep -vE '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' \
  | awk '{ if ($1=="sqrtf") printf "sqrtf = 0x801C4030;\n"; else printf "%s = 0x80400000;\n", $1 }' >> $TD/syms.ld
# .text AT the real address, so internal j/branch/%hi/%lo resolve as the ROM's.
# SUBALIGN(4): the assembler gives .text 2**4 alignment, and both `. = ADDR;
# .text : {}` and `.text ADDR : {}` then round the INPUT section up to
# 0x8016A060 -- 8 bytes past the function -- so every absolute `j` target
# differed from the ROM by 2 words (fixed 2026-10-30: +21 exact, branch-len
# 307 -> 286; the whole history before that date measured with this skew).
# .rodata 0x80107B90 SUBALIGN(8): pins our pool at the ROM's pool start (the
# "Blur" string, then the li.s/li.d literals and the jump tables in emission
# order), so %hi/%lo of every literal and jtbl compare EXACTLY; SUBALIGN(8)
# keeps the 2**4 input alignment from padding the start while honouring the
# jump tables' .align 3.  With this, "pool"-class rows are no longer a
# harness artefact -- ./w pool audits them.
{ echo "SECTIONS { .text 0x8016A058 : SUBALIGN(4) { *(.text) } .rodata 0x80107B90 : SUBALIGN(8) { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }"
  cat $TD/syms.ld; } > $TD/link.ld
mips-unknown-linux-gnu-ld -T $TD/link.ld --no-check-sections -o $TD/y.elf $TD/y.o
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text $TD/y.elf $TD/y.bin
TMPD=$TD ${PYTHON:-python3} "$M/${BYTESPY:-bytes.py}" "$@"
