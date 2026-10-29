# secrun.sh secNN -- probe one section from sections.c and score it with secdiff
# QUIET=1 secrun.sh secNN for score only
set -e
for _d in /nix/store/*-mips-unknown-linux-gnu-binutils-2.46/bin; do [ -d "$_d" ] && PATH="$_d:$PATH"; done
export PATH  # glob-resolved 2026-10-29: exact store hashes get GC'd
M=$(cd "$(dirname "$0")" && pwd)
cd glover
read CF LO HI < <(${PYTHON:-python3} "$M/probe.py" "$1")
bash "$M/build.sh" "$CF" "$M/secdiff.py" asm/nonmatchings/code_80165340/func_8016A058.s "$LO" "$HI"
