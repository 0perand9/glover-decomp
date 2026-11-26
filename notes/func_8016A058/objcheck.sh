#!/bin/sh
# objcheck.sh -- quick check for the landed func_8016A058 (and the rest of
# src/code_80165340.c): compile the file through the Makefile's own rule, link
# the one object alone at its ROM addresses, and compare its .text and .rodata
# with baserom.z64.
#
#   sh notes/func_8016A058/objcheck.sh [-v] [-n N]
#
#   -v     disassemble a window around each differing run (ROM | ours)
#   -n N   show at most N differing runs (default 8)
#
# It is NOT the gate: every commit is still gated on `make verify`.  What it
# adds is where a difference is (the function's text, its pool, or another
# function of the object) and what the instructions are, without reading a
# whole-ROM cmp.  Checked against `make verify` in both directions when it was
# written (2026-11-26): it passes on the landed file, and with one instruction
# changed (`0x1E` -> `0x1F` in the tail's `*fp = 0x1E`) both fail, this one
# naming 0x801715F0.
#
# Needs: a split (asm/ for the file's pragmas) and build/glover.elf from a
# previous `make verify`, which supplies the address of every symbol the
# object leaves undefined.  A name the ELF does not have (a declaration you
# have just introduced) is resolved from the address in its name and reported;
# such a build will not link for real until the name exists.
#
# Exit status: 0 identical, 1 different, 2 could not build.
set -eu
M=$(cd "$(dirname "$0")" && pwd)
R=$(cd "$M/../.." && pwd)
cd "$R"

if ! command -v mips-unknown-linux-gnu-ld >/dev/null 2>&1 || ! command -v make >/dev/null 2>&1; then
    [ -n "${OBJCHECK_REENTERED:-}" ] && { echo "objcheck: no make / mips binutils even inside shell.nix"; exit 2; }
    PRIMARY=$(cd "$(git rev-parse --git-common-dir)/.." && pwd)
    SHELLNIX=$R/shell.nix; [ -f "$SHELLNIX" ] || SHELLNIX=$PRIMARY/shell.nix
    OBJCHECK_REENTERED=1 exec nix-shell "$SHELLNIX" --run "OBJCHECK_REENTERED=1 sh '$M/objcheck.sh' $*"
fi
if [ -z "${PYTHON:-}" ]; then
    PRIMARY=$(cd "$(git rev-parse --git-common-dir)/.." && pwd)
    for c in "$R/../.venv/bin/python" "$PRIMARY/../.venv/bin/python"; do
        if [ -x "$c" ]; then PYTHON=$c; break; fi
    done
fi
[ -n "${PYTHON:-}" ] || { echo "objcheck: set PYTHON"; exit 2; }

O=build/objcheck
OBJ=build/src/code_80165340.c.o
mkdir -p $O
[ -f build/glover.elf ] || { echo "objcheck: no build/glover.elf -- run make verify once first"; exit 2; }
if ! make PYTHON="$PYTHON" $OBJ > $O/make.log 2>&1; then
    echo "objcheck: COMPILE FAILED"; grep -vE "used \\\$at|^(gcc|tools/|mips-|/|#)" $O/make.log | head -30; exit 2
fi

P=mips-unknown-linux-gnu
$P-nm -u $OBJ | awk '{print $NF}' | sort -u > $O/undef.txt
$P-nm build/glover.elf | awk 'NF==3 {print $3, $1}' | sort -u > $O/elfsyms.txt
"$PYTHON" - "$O" <<'EOF'
import re, sys
o = sys.argv[1]
tab = dict(l.split() for l in open(o + '/elfsyms.txt'))
out = []; guessed = []; bad = []
for n in open(o + '/undef.txt').read().split():
    if n in tab:
        out.append('%s = 0x%s;' % (n, tab[n]))
    else:
        m = re.match(r'(?:D_|func_|jtbl_)([0-9A-Fa-f]{8})$', n)
        if m:
            out.append('%s = 0x%s;' % (n, m.group(1))); guessed.append(n)
        else:
            bad.append(n)
open(o + '/syms.ld', 'w').write('\n'.join(out) + '\n')
if guessed:
    print('objcheck: NOT IN build/glover.elf, address taken from the name: ' + ' '.join(guessed))
if bad:
    print('objcheck: cannot resolve: ' + ' '.join(bad)); sys.exit(2)
EOF
{ echo "SECTIONS { .rodata 0x80107710 : { *(.rodata*) } .text 0x80165340 : { *(.text) } .data : { *(.data*) } .bss : { *(.bss*) *(COMMON) } /DISCARD/ : { *(.reginfo) *(.MIPS.abiflags) *(.pdr) *(.mdebug*) *(.gnu.attributes) } }"
  cat $O/syms.ld; } > $O/link.ld
$P-ld -T $O/link.ld --no-check-sections -o $O/obj.elf $OBJ 2> $O/ld.err || { echo "objcheck: LINK OF THE OBJECT FAILED"; head -20 $O/ld.err; exit 2; }
$P-objcopy -O binary --only-section=.text $O/obj.elf $O/text.bin
$P-objcopy -O binary --only-section=.rodata $O/obj.elf $O/rodata.bin
exec "$PYTHON" "$M/objcheck.py" "$O" "$@"
