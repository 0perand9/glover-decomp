# tryreal.sh -- swap the real func_8016A058.c in for the GLOBAL_ASM pragma,
# build the ROM, verify, then ALWAYS put the pragma back.
set -e
M=$(cd "$(dirname "$0")" && pwd)
R=.
. "$M/env.sh"
cd $R
SRC=src/code_80165340.c
PRAGMA='#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8016A058.s")'
# the build cc line is `-Iinclude -I. -Isrc/`, so types.h has to sit at the
# repo root for `#include "types.h"` to resolve. Removed again on exit.
trap 'cp "$SRC.tryreal.bak" "$SRC"; rm -f "$SRC.tryreal.bak" "$R/types.h"; echo "[restored $SRC]"' EXIT
cp "$SRC" "$SRC.tryreal.bak"
cp "$M/types.h" "$R/types.h"
${PYTHON:-python3} "$M/wire.py" >/dev/null
${PYTHON:-python3} - "$SRC" "$M/func_8016A058.c" "$PRAGMA" <<'PY'
import sys
src, body, pragma = sys.argv[1], sys.argv[2], sys.argv[3]
s = open(src).read()
assert pragma in s, "pragma not found -- already swapped?"
open(src,'w').write(s.replace(pragma, open(body).read(), 1))
PY
echo "[building with the real C ...]"
make verify 2>&1 | tail -25
