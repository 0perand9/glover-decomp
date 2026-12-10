#!/usr/bin/env python3
"""
Compare the symbol tables of two linked ELFs: every symbol of the old link
must be at the same address in the new one.

`make verify` compares ROM bytes, and .bss is not in the ROM: a change to the
layout that moved a .bss variable would pass it. This is the check for that,
for every section. Run it against the ELF of a build you trust:

    symcheck.py OLD.elf NEW.elf [--nm NM] [--ignore-missing REGEX] [-v]

A name that occurs more than once (file-scope statics of the same name in two
objects, local labels, macro.inc's guard) is compared as the set of its
addresses: two objects merged into one change how often a name occurs, not
where anything is.

Failures:
  moved     a name whose address(es) differ
  missing   a name an OBJECT defined in the old ELF (code, data or .bss) that
            the new one does not have

Information (listed with -v):
  dropped   an absolute name (nm type A: a linker-script assignment, such as
            splat's undefined_*_auto.txt wrote) that the new ELF does not
            have. The new link succeeded, so nothing references it: it was
            an alias no object used.
  new       a name only the new ELF has

Renames: a name the old ELF has and the new one does not, which
notes/names/*.tsv renamed (func, var and static rows, followed through a
chain a -> b -> c), is looked up under its new name; at the same address it
is "renamed" (listed with -v), elsewhere it is "moved". --no-renames turns
this off.

--ignore-missing takes a regular expression for object-defined names whose
disappearance is expected. The default covers splat's "<name>.NON_MATCHING"
markers, which only its generated assembly defines, and the
_binary_<path>_start/_end names objcopy gives a wrapped binary, which are
spelled after the file's path and change when it moves (boot.bin to the
extracted IPL3). Exit status 0 when nothing moved
and nothing is missing.
"""
import argparse
import glob
import os
import re
import subprocess
import sys
from collections import defaultdict


def symbols(nm, path):
    out = subprocess.run([nm, "--no-sort", path], check=True, capture_output=True,
                         text=True).stdout
    addrs, kinds = defaultdict(list), defaultdict(set)
    for line in out.splitlines():
        parts = line.split()
        if len(parts) != 3:
            continue            # undefined ("U name") or malformed
        addr, kind, name = parts
        addrs[name].append(int(addr, 16) & 0xFFFFFFFF)
        kinds[name].add(kind)
    return {k: sorted(set(v)) for k, v in addrs.items()}, kinds


ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))


def renames():
    """old name -> newest name, through notes/names/*.tsv."""
    fwd = {}
    for f in sorted(glob.glob(os.path.join(ROOT, "notes", "names", "*.tsv"))):
        for ln in open(f):
            if not ln.strip() or ln.lstrip().startswith("#"):
                continue
            c = [x.strip() for x in ln.rstrip("\n").split("\t")]
            if len(c) >= 3 and c[0] in ("func", "var", "static"):
                fwd[c[1]] = c[2]
    out = {}
    for o in fwd:
        n, seen = o, set()
        while n in fwd and n not in seen:
            seen.add(n)
            n = fwd[n]
        out[o] = n
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("old")
    ap.add_argument("new")
    ap.add_argument("--nm", default="mips-unknown-linux-gnu-nm")
    ap.add_argument("--ignore-missing", default=r"\.NON_MATCHING$|^_binary_")
    ap.add_argument("-v", "--verbose", action="store_true",
                    help="also list dropped, renamed and new names")
    ap.add_argument("--no-renames", action="store_true",
                    help="do not follow notes/names/*.tsv's renames")
    a = ap.parse_args()

    (old, okind), (new, _) = symbols(a.nm, a.old), symbols(a.nm, a.new)
    ignore = re.compile(a.ignore_missing) if a.ignore_missing else None
    moved = sorted(n for n in old if n in new and old[n] != new[n])
    gone = sorted(n for n in old if n not in new)
    ren = {} if a.no_renames else renames()
    renamed = [n for n in gone if ren.get(n) in new and new[ren[n]] == old[n]]
    moved += [n for n in gone if ren.get(n) in new and new[ren[n]] != old[n]]
    gone = [n for n in gone if ren.get(n) not in new]
    dropped = [n for n in gone if okind[n] == {"A"}]
    ignored = [n for n in gone if n not in dropped and ignore and ignore.search(n)]
    missing = [n for n in gone if n not in dropped and n not in ignored]
    taken = {ren[n] for n in renamed}
    added = sorted(n for n in new if n not in old and n not in taken)

    def fmt(v):
        return ",".join("%08X" % x for x in v)

    for n in moved:
        print("moved    %-32s %s -> %s" % (n, fmt(old[n]), fmt(new.get(n, new.get(ren.get(n), [])))))
    for n in missing:
        print("missing  %-32s %s" % (n, fmt(old[n])))
    if a.verbose:
        for n in dropped:
            print("dropped  %-32s %s" % (n, fmt(old[n])))
        for n in renamed:
            print("renamed  %-32s %s  now %s" % (n, fmt(old[n]), ren[n]))
        for n in added:
            print("new      %-32s %s" % (n, fmt(new[n])))
    same = sum(1 for n in old if n in new and old[n] == new[n])
    print("symcheck: %d names at the same address, %d renamed (notes/names), %d moved, %d missing; "
          "%d unreferenced absolute names dropped, %d markers ignored, %d new"
          % (same, len(renamed), len(moved), len(missing), len(dropped), len(ignored), len(added)))
    return 1 if moved or missing else 0


if __name__ == "__main__":
    sys.exit(main())
