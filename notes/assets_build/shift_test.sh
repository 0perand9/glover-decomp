#!/usr/bin/env bash
# The shift test for the asset region (notes/assets_build/README.md). Run from
# the checkout, inside the project's nix-shell, with a verified build and an
# unedited assets_dump/:
#     bash notes/assets_build/shift_test.sh /some/scratch/dir [file] [bytes]
# It copies rom_files/ to the scratch dir, appends [bytes] of incompressible
# data to [file] there (default: the first texture bank, so every file behind
# it moves), links the tree against that copy, and checks with shiftcheck.py
# that every reference to every moved file followed it. assets_dump/ is not
# touched. It finishes by relinking against assets_dump/ and checking the ROM
# is the original again.
set -e
S=${1:?scratch dir}
F=${2:-texbanks/00_TITLE_TEX_BANK.bin}
N=${3:-65536}
PY=${PYTHON:-$(for p in .venv/bin/python ../.venv/bin/python python3; do command -v "$p" && break; done)}
D=${ASSET_DUMP:-assets_dump}
mkdir -p $S/b0 $S/b1
rm -rf $S/dump
mkdir -p $S/dump
cp -r $D/manifest.json $D/rom_files $S/dump/

link() {  # $1: output dir. The link make just did, again with --emit-relocs.
    make -Bn PYTHON=$PY build/glover.elf | grep -- '-ld ' \
      | sed "s| -o build/glover.elf| --emit-relocs -o $1/er.elf|; s|-Map build/glover.map|-Map $1/er.map|" \
      | bash
    cp build/glover.z64 build/assets_syms.ld $1/
}

make PYTHON=$PY build/glover.z64 > $S/b0/make.log 2>&1
link $S/b0

$PY - "$S/dump/rom_files/$F" "$N" <<'PYEOF'
import random, sys
path, n = sys.argv[1], int(sys.argv[2])
r = random.Random(1)
with open(path, "ab") as f:
    f.write(bytes(r.randrange(256) for _ in range(n)))
PYEOF
trap 'make PYTHON='$PY' build/glover.z64 > '$S'/restore.log 2>&1 && make PYTHON='$PY' verify-quick' EXIT
make PYTHON=$PY ASSET_DUMP=$S/dump build/glover.z64 > $S/b1/make.log 2>&1
grep -A30 '^warning: ' $S/b1/make.log | grep -v '^PYTHONPATH' | head -8 || true
link $S/b1
$PY notes/assets_build/shiftcheck.py $S/b0 $S/b1
