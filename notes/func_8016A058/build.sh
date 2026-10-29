set -e
TD=$(mktemp -d)
CF=$1; shift
cpp -nostdinc -Iinclude -I. -I"$(dirname "$CF")" "$CF" -o $TD/x.i
tools/sn272/cc1-sn0001 $TD/x.i -o $TD/x.s -O2 -G0 -quiet
${PYTHON:-python3} tools/fixup_asm.py $TD/x.s $TD/y.s
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o $TD/y.o $TD/y.s 2>/dev/null
# Resolve every D_/func_/jtbl_ symbol to the address its own name encodes, then
# link, so %hi/%lo carry real values and struct offsets compare against the ROM.
mips-unknown-linux-gnu-nm -u $TD/y.o | awk '{print $NF}' | sort -u \
  | grep -E '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' \
  | sed -E 's/^(.*_)([0-9A-Fa-f]{8})(f?)$/\1\2\3 = 0x\2;/' > $TD/syms.ld
# anything left (real names, rodata labels) gets parked somewhere harmless
mips-unknown-linux-gnu-nm -u $TD/y.o | awk '{print $NF}' | sort -u \
  | grep -vE '^(D_|func_|jtbl_)[0-9A-Fa-f]{8}f?$' \
  | awk '{ if ($1=="sqrtf") printf "sqrtf = 0x801C4030;\n"; else printf "%s = 0x80400000;\n", $1 }' >> $TD/syms.ld
{ echo "SECTIONS { . = 0x80100000; .text : { *(.text) } .rodata : { *(.rodata*) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } }"
  cat $TD/syms.ld; } > $TD/link.ld
mips-unknown-linux-gnu-ld -T $TD/link.ld --no-check-sections -o $TD/y.elf $TD/y.o
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text $TD/y.elf $TD/y.bin
TMPD=$TD ${PYTHON:-python3} "$@"
