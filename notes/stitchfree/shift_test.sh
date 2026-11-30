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
PY=${PYTHON:-python3}
C=src/code_80133E60.c
git diff --quiet -- $C || { echo "$C has uncommitted changes"; exit 1; }
mkdir -p $S/b0 $S/b1
cp build/glover.elf build/glover.z64 build/glover.map $S/b0/
$PY notes/stitchfree/xref.py dump $S/b0/xref.tsv
$PY - <<'PYEOF'
p = 'src/code_80133E60.c'
s = open(p).read()
for a, pad in (('s32 D_801EC740 = 1;\n', 'u8 SHIFT_TEST_DATA[16] = { 0 };\n'), ('s32 D_801FA9E0;\n', 'u8 SHIFT_TEST_BSS[16];\n')):
    assert s.count(a) == 1
    s = s.replace(a, pad + a)
open(p, 'w').write(s)
PYEOF
trap 'git checkout -- '$C'; touch '$C TERM INT EXIT
make PYTHON=$PY build/glover.z64 > $S/b1/make.log 2>&1
cp build/glover.elf build/glover.z64 build/glover.map $S/b1/
$PY notes/stitchfree/xref.py dump $S/b1/xref.tsv
$PY notes/stitchfree/shiftcheck.py $S/b0 $S/b1
