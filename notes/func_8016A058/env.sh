# source this to get make + mips binutils on PATH
# Resolved by glob on 2026-10-29: exact store hashes get GC'd between sessions,
# the name pattern does not change. All matching dirs are prepended; the -d guard
# keeps this working even when the store is momentarily empty (nix-shell shell.nix
# --run 'make verify' re-materialises them).
for _d in /nix/store/*-gnumake-4.4.1/bin /nix/store/*-mips-unknown-linux-gnu-binutils-2.46/bin; do
    [ -d "$_d" ] && PATH="$_d:$PATH"
done
export PATH
