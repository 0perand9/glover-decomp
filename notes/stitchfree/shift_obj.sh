#!/usr/bin/env bash
# The shift test of shift_test.sh for any object that defines its globals.
# NOTE: it leaves the SHIFTED link in build/; rebuild (make verify) before
# running it again, or the next run compares against a shifted baseline.
#     bash notes/stitchfree/shift_obj.sh SCRATCH FILE 'DATA ANCHOR' 'BSS ANCHOR' 'D0 DEND B0 BEND'
# Each anchor is the exact text of the object's first .data / .bss definition
# line ('' when the object has no such section); the four hex addresses are
# its extents (0 0 for a missing section). Same contract as shift_test.sh:
# run on a tree whose build/ is VERIFIED, inside the nix-shell; the source is
# restored and build/ holds the shifted link afterwards, so `make verify`.
set -e
S=${1:?scratch dir}; C=${2:?file}; DA=$3; BA=$4; export SHIFT_EXTENTS=${5:?extents}
PY=${PYTHON:-$(for p in .venv/bin/python ../.venv/bin/python python3; do command -v "$p" && break; done)}
git diff --quiet -- $C || { echo "$C has uncommitted changes"; exit 1; }
mkdir -p $S/b0 $S/b1
cp build/glover.elf build/glover.z64 build/glover.map $S/b0/
$PY notes/stitchfree/xref.py dump $S/b0/xref.tsv
C="$C" DA="$DA" BA="$BA" $PY - <<'PYEOF'
import os
p = os.environ['C']
s = open(p).read()
a = os.environ['DA']
if a:
    a += '\n'
    assert s.count(a) == 1, a
    s = s.replace(a, 'u8 SHIFT_TEST_DATA[16] = { 0 };\n' + a)
# The .bss pad goes ABOVE every #include: the block is in first-DECLARATION
# order and include/variables.h declares the object's .bss globals, so a pad
# written beside the definitions would land at the end of the block.
if os.environ['BA']:
    assert s.count(os.environ['BA'] + '\n') == 1
    s = 'unsigned char SHIFT_TEST_BSS[16];\n' + s
open(p, 'w').write(s)
PYEOF
trap 'git checkout -- '$C'; touch '$C TERM INT EXIT
make PYTHON=$PY build/glover.z64 > $S/b1/make.log 2>&1
cp build/glover.elf build/glover.z64 build/glover.map $S/b1/
$PY notes/stitchfree/xref.py dump $S/b1/xref.tsv
$PY notes/stitchfree/shiftcheck.py $S/b0 $S/b1
