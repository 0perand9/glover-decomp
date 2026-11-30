#!/usr/bin/env bash
# inside the project's nix-shell: cc0.sh /abs/cand.c /abs/out.o [-da]   (it cds to the checkout)
# cpp | cc1-sn0001 -O0 -G0 | fixup_asm | as -O1 : the commands the Makefile runs for src/code_80133E60.c
W=$(cd "$(dirname "$0")/../.." && pwd)
cd $W
T=$(mktemp -d)
${PYTHON:-python3} tools/asm_processor.py strip "$1" "$T/x.c" >/dev/null || exit 1
cpp -nostdinc -Iinclude -I. -Isrc "$T/x.c" -o "$T/x.i" || exit 1
tools/sn272/cc1-sn0001 "$T/x.i" -o "$T/x.s" -O0 -G0 -quiet $3 || exit 1
${PYTHON:-python3} tools/fixup_asm.py "$T/x.s" "$T/y.s"
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -Iinclude -I. -o "$2" "$T/y.s" || exit 1
cp "$T/x.s" "${2%.o}.raw.s"; cp "$T/y.s" "${2%.o}.fix.s"
if [ -n "$3" ]; then mkdir -p "${2%.o}.dumps"; cp "$T"/x.i.* "${2%.o}.dumps/" 2>/dev/null; fi
rm -rf "$T"
