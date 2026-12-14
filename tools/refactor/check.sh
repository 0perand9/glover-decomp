#!/usr/bin/env bash
# The refactor's per-step check: clean build, verify, objcheck, symcheck
# against a reference ELF, layout-check, the .bss rule. Usage:
#   tools/refactor/check.sh REF.elf [split]
# `split` re-splits from scratch first (for glover.yaml changes). Keeps
# assets_dump/. Copies the new ELF to /tmp/opencode/refactor/elf/last.elf.
set -u
REF=$1
cd "$(dirname "$0")/../.."
PY=${PYTHON:-$(for p in .venv/bin/python ../.venv/bin/python python3; do command -v "$p" && break; done)}
run() { nix-shell shell.nix --run "$*"; }
fail=0
if [ "${2:-}" = split ]; then
  rm -rf asm assets build linker_scripts/glover.ld linker_scripts/undefined_*_auto.txt
  run "make PYTHON=$PY split" > /tmp/opencode/refactor/split.log 2>&1 || { echo "SPLIT FAILED"; tail -5 /tmp/opencode/refactor/split.log; exit 1; }
  echo "split: ok"
else
  find build -mindepth 1 -maxdepth 1 ! -name splat -exec rm -rf {} +
fi
run "make PYTHON=$PY verify" > /tmp/opencode/refactor/verify.log 2>&1
grep -aq 'build matches baserom byte-for-byte' /tmp/opencode/refactor/verify.log && echo "verify: byte-identical" || { echo "VERIFY FAILED"; grep -a -E 'rror|MISMATCH' /tmp/opencode/refactor/verify.log | head; fail=1; }
run "make -s PYTHON=$PY objcheck" 2>&1 | grep -a -E '^(objcheck|DIFFERS|NEW|MISSING|    )' || fail=1
run "make -s PYTHON=$PY symcheck REF=$REF" 2>&1 | grep -a -E 'symcheck|missing|moved' | head -5
run "make -s PYTHON=$PY layout-check" 2>&1 | grep -a layout_check
$PY notes/reconcile/var.py check > /tmp/opencode/refactor/varcheck.txt && echo "var.py check: ok ($(grep -c 'globals, all' /tmp/opencode/refactor/varcheck.txt) all, $(grep -c 'globals, none' /tmp/opencode/refactor/varcheck.txt) none)" || { echo "VAR CHECK FAILED"; grep -E 'VIOL|ORDER|not built' /tmp/opencode/refactor/varcheck.txt; fail=1; }
mkdir -p /tmp/opencode/refactor/elf && cp build/glover.elf /tmp/opencode/refactor/elf/last.elf
exit $fail
