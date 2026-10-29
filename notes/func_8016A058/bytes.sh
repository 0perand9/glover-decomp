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
# .text AT the real address, so internal j/branch/%hi/%lo resolve as the ROM's
{ echo "SECTIONS { . = 0x8016A058; .text : { *(.text) } .rodata : { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }"
  cat $TD/syms.ld; } > $TD/link.ld
mips-unknown-linux-gnu-ld -T $TD/link.ld --no-check-sections -o $TD/y.elf $TD/y.o
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text $TD/y.elf $TD/y.bin
TMPD=$TD ${PYTHON:-python3} "$M/${BYTESPY:-bytes.py}" "$@"
