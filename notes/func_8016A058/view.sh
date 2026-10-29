#!/bin/sh
# view.sh -- rebuild func_8016A058.c and regenerate the side-by-side HTML diff.
# Run from the glover repo root; writes notes/func_8016A058/asmdiff.html.
for _d in /nix/store/*-mips-unknown-linux-gnu-binutils-2.46/bin; do [ -d "$_d" ] && PATH="$_d:$PATH"; done
export PATH  # glob-resolved 2026-10-29: exact store hashes get GC'd
M=$(cd "$(dirname "$0")" && pwd)
python3 "$M/wire.py" >/dev/null
VIEWOUT="$M/asmdiff.html" BYTESPY=viewer.py sh "$M/bytes.sh"
