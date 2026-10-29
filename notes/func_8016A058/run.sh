set -e
TD=$(mktemp -d); W=$(dirname "$1")
cpp -nostdinc -Iinclude -I. -I"$W" "$1" -o $TD/x.i
tools/sn272/cc1-sn0001 $TD/x.i -o $TD/x.s -O2 -G0 -quiet
${PYTHON:-python3} tools/fixup_asm.py $TD/x.s $TD/y.s
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o $TD/y.o $TD/y.s 2>/dev/null
mips-unknown-linux-gnu-objcopy -O binary --only-section=.text $TD/y.o $TD/y.bin
TD=$TD ${PYTHON:-python3} "$W/measure.py"
