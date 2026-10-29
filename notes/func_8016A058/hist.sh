set -e
M=$(cd "$(dirname "$0")" && pwd)
TD=$(mktemp -d)
cpp -nostdinc -Iinclude -I. -I$M $M/func_8016A058.c -o $TD/x.i
tools/sn272/cc1-sn0001 $TD/x.i -o $TD/x.s -O2 -G0 -quiet 2>/dev/null
${PYTHON:-python3} tools/fixup_asm.py $TD/x.s $TD/y.s
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o $TD/y.o $TD/y.s 2>/dev/null
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text $TD/y.o $TD/y.bin
${PYTHON:-python3} "$M/hist.py" "$TD/y.bin"
