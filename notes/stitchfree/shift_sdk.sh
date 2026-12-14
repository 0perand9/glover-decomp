#!/usr/bin/env bash
# The shift test over the SDK objects' data (notes/SDK_DATA.md). Pads 16 bytes
# at the head of os/initialize.c's .data (the lowest SDK .data this branch
# defines) and a 16-byte static at the head of its .bss (a .lcomm, so it is
# laid out ahead of the object's COMMON block and so ahead of __osFinalrom).
# Every SDK .data address from 0x801F43D0 up must then move +16 and every
# .bss address from 0x802AD3A0 up +32. Same contract as shift_obj.sh: run on
# a VERIFIED build/ inside the nix-shell; `make verify` afterwards.
#     bash notes/stitchfree/shift_sdk.sh SCRATCH
set -e
S=${1:?scratch dir}; C=src/libultra/os/initialize.c
export SHIFT_EXTENTS='801F43D0 801F5680 802AD3A0 802B0D10'
PY=${PYTHON:-$(for p in .venv/bin/python ../.venv/bin/python python3; do command -v "$p" && break; done)}
git diff --quiet -- $C || { echo "$C has uncommitted changes"; exit 1; }
mkdir -p $S/b0 $S/b1
cp build/glover.elf build/glover.z64 build/glover.map $S/b0/
$PY notes/stitchfree/xref.py dump $S/b0/xref.tsv
C="$C" $PY - <<'PYEOF'
import os
p = os.environ['C']
s = open(p).read()
a = 'OSTime osClockRate = OS_CLOCK_RATE;\n'
assert s.count(a) == 1
s = s.replace(a, 'u8 SHIFT_TEST_DATA[16] = { 0 };\nstatic u8 SHIFT_TEST_BSS[16];\n' + a)
open(p, 'w').write(s)
PYEOF
trap 'git checkout -- '$C'; touch '$C TERM INT EXIT
make PYTHON=$PY build/glover.z64 > $S/b1/make.log 2>&1 || true
cp build/glover.elf build/glover.z64 build/glover.map $S/b1/
$PY notes/stitchfree/xref.py dump $S/b1/xref.tsv
$PY notes/stitchfree/shiftcheck.py $S/b0 $S/b1
