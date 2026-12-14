#!/usr/bin/env bash
# The shift test for src/code_80133E60.c (notes/STITCH_FREE.md). Run from the
# checkout, inside the project's nix-shell, on a tree whose build/ is a
# VERIFIED build:
#     bash notes/stitchfree/shift_test.sh /some/scratch/dir
# It saves that build's link, puts 16 bytes of padding at the head of the
# object's .data and of its .bss, relinks, compares, and restores the source.
# The shifted ROM does not match and is never meant to; nothing is committed.
set -e
S=${1:?scratch dir}
PY=${PYTHON:-$(for p in .venv/bin/python ../.venv/bin/python python3; do command -v "$p" && break; done)}
# Another object: SHIFT_C=src/x.c SHIFT_DATA_ANCHOR='first .data definition line'
# [SHIFT_BSS_ANCHOR='first .bss definition line'] and the SHIFT_* extents
# shiftcheck.py reads. The script leaves the SHIFTED link in build/: run
# `make verify` before the next shift test, or that test's baseline is wrong. For a file whose .bss include/variables.h declares
# (the header's .bss rule), anchor the .bss pad on '#include "variables.h"':
# the pad has to be DECLARED first to land first.
C=${SHIFT_C:-src/code_80133E60.c}
DA=${SHIFT_DATA_ANCHOR:-'s32 D_801EC740 = 1;'}
BA=${SHIFT_BSS_ANCHOR-'s32 D_801FA9E0;'}
export C DA BA
git diff --quiet -- $C || { echo "$C has uncommitted changes"; exit 1; }
mkdir -p $S/b0 $S/b1
cp build/glover.elf build/glover.z64 build/glover.map $S/b0/
$PY notes/stitchfree/xref.py dump $S/b0/xref.tsv
$PY - <<'PYEOF'
import os
p = os.environ['C']
s = open(p).read()
pads = [(os.environ['DA'] + '\n', 'u8 SHIFT_TEST_DATA[16] = { 0 };\n')]
if os.environ['BA']:
    pads.append((os.environ['BA'] + '\n', 'u8 SHIFT_TEST_BSS[16];\n'))
for a, pad in pads:
    assert s.count(a) == 1, a
    s = s.replace(a, pad + a)
open(p, 'w').write(s)
PYEOF
trap 'git checkout -- '$C'; touch '$C TERM INT EXIT
make PYTHON=$PY build/glover.z64 > $S/b1/make.log 2>&1
cp build/glover.elf build/glover.z64 build/glover.map $S/b1/
$PY notes/stitchfree/xref.py dump $S/b1/xref.tsv
$PY notes/stitchfree/shiftcheck.py $S/b0 $S/b1
