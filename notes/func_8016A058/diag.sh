# diag.sh secNN [-v]  -- categorised aligned diff for one section
M=$(cd "$(dirname "$0")" && pwd)
cd glover
for _d in /nix/store/*-mips-unknown-linux-gnu-binutils-2.46/bin; do [ -d "$_d" ] && PATH="$_d:$PATH"; done
export PATH  # glob-resolved 2026-10-29: exact store hashes get GC'd
read _ LO HI < <(${PYTHON:-python3} "$M/probe.py" "$1" /dev/null)
shift
BYTESPY=secdiag.py bash "$M/bytes.sh" "$LO" "$HI" "$@"
