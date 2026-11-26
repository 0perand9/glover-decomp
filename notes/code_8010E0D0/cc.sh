#!/usr/bin/env bash
# inside the project's nix-shell: cc.sh cand.c out.o [-da]
# cpp | cc1-sn0001 -O2 -G0 | fixup_asm | as -O1: the commands tools/try_match.sh
# runs for a game TU. Leaves out.raw.s beside the object, and with -da the
# pass dumps in out.dumps/.
W=$(cd "$(dirname "$0")/../.." && pwd)
cd $W
T=$(mktemp -d)
cpp -nostdinc -Iinclude -I. "$1" -o "$T/x.i" || exit 1
tools/sn272/cc1-sn0001 "$T/x.i" -o "$T/x.s" -O2 -G0 -quiet $3 || exit 1
${PYTHON:-python3} tools/fixup_asm.py "$T/x.s" "$T/y.s"
mips-unknown-linux-gnu-as -EB -march=vr4300 -mabi=32 -no-pad-sections -O1 -o "$2" "$T/y.s" || exit 1
cp "$T/x.s" "${2%.o}.raw.s"
if [ -n "$3" ]; then mkdir -p "${2%.o}.dumps"; cp "$T"/x.i.* "${2%.o}.dumps/" 2>/dev/null; fi
