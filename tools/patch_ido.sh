#!/usr/bin/env bash
# Point the IDO recomp binaries at the Nix dynamic loader.
#
# The ido-static-recomp releases are built for generic Linux and hardcode
# /lib64/ld-linux-x86-64.so.2, which does not exist on NixOS. patchelf rewrites
# the interpreter and RPATH so they run here. Safe to re-run; it is idempotent.
set -euo pipefail

LOADER="$(nix-build '<nixpkgs>' -A glibc --no-out-link)/lib/ld-linux-x86-64.so.2"
RPATH="$(nix-build '<nixpkgs>' -A glibc --no-out-link)/lib"
echo "loader: $LOADER"

[ -e "$LOADER" ] || { echo "error: loader not found" >&2; exit 1; }

patched=0 skipped=0
for f in tools/ido/* tools/ido53/*; do
    [ -f "$f" ] || continue
    # ELF magic check
    [ "$(head -c4 "$f" | od -An -tx1 | tr -d ' \n')" = "7f454c46" ] || { skipped=$((skipped+1)); continue; }
    # Only patch executables that actually request an interpreter; shared
    # objects have none and patching them would corrupt the file.
    if patchelf --print-interpreter "$f" >/dev/null 2>&1; then
        patchelf --set-interpreter "$LOADER" --set-rpath "$RPATH" "$f"
        chmod +x "$f"
        patched=$((patched+1))
    else
        skipped=$((skipped+1))
    fi
done
echo "patched $patched binaries, skipped $skipped non-executables"
