#!/usr/bin/env python3
"""
Partition one cluster .c into several, at translation-unit seams.

An object file gets exactly one .rodata block, so a C file can only own one
contiguous run of the ROM's read-only data. Where the original build used
several source files, ours has to as well.

Doing this by declaring new splat segments does not work: splat only generates
a .c that does not already exist, so a new segment arrives as a fresh file whose
function decomposition disagrees with the bodies already decompiled next door,
and the two then claim the same rodata. Partitioning the existing file instead
keeps the exact set of units that already builds, so splat has nothing to
regenerate and the byte-exact output is preserved.

    tools/split_tu.py <cluster> <first-func>:<new-cluster> [...]

Each new cluster takes the units from its first function up to the next split
point. The shared header (types, externs, prototypes) is copied to every part --
it must contain declarations only, never definitions, or the copies would
collide at link time.
"""
import re
import sys

PRAGMA = re.compile(r'^\s*#pragma\s+GLOBAL_ASM\s*\(\s*"([^"]*)/(func_[0-9A-F]+)\.s"\s*\)')
CDEF = re.compile(r'^[A-Za-z_][A-Za-z0-9_ \*]*\b(func_[0-9A-F]+)\s*\([^;{]*\)\s*\{')


def units_of(lines):
    """[(start_line, name)] for every function unit, in file order."""
    out = []
    for i, l in enumerate(lines):
        m = PRAGMA.match(l) or CDEF.match(l)
        if not m:
            continue
        start = i
        # pull a doc comment immediately above into the unit
        j = i - 1
        if j >= 0 and lines[j].rstrip().endswith('*/'):
            while j >= 0 and '/*' not in lines[j]:
                j -= 1
            if j >= 0:
                start = j
        out.append((start, m.group(m.lastindex)))
    return out


def main():
    if len(sys.argv) < 3:
        raise SystemExit(__doc__)
    cluster = sys.argv[1]
    splits = [a.split(':', 1) for a in sys.argv[2:]]

    path = "src/%s.c" % cluster
    lines = open(path).read().splitlines(keepends=True)
    units = units_of(lines)
    if not units:
        raise SystemExit("no function units found in %s" % path)
    names = [n for _, n in units]

    idx = []
    for fn, _ in splits:
        if fn not in names:
            raise SystemExit("split point %s is not a unit of %s" % (fn, cluster))
        idx.append(names.index(fn))
    if idx != sorted(idx) or len(set(idx)) != len(idx):
        raise SystemExit("split points must be in file order and distinct")

    header = "".join(lines[:units[0][0]])
    bounds = [0] + idx + [len(units)]
    parts = [cluster] + [new for _, new in splits]

    for pi, part in enumerate(parts):
        lo, hi = bounds[pi], bounds[pi + 1]
        if lo == hi:
            raise SystemExit("part %s would be empty" % part)
        start = units[lo][0]
        end = units[hi][0] if hi < len(units) else len(lines)
        body = "".join(lines[start:end])
        # a pragma must point at its own cluster's nonmatchings directory
        body = re.sub(r'(asm/nonmatchings/)[A-Za-z0-9_]+(/func_[0-9A-F]+\.s)',
                      r'\g<1>%s\g<2>' % part, body)
        open("src/%s.c" % part, "w").write(header + body)
        kinds = [("asm" if PRAGMA.match(lines[units[k][0]]) or
                  PRAGMA.match(lines[units[k][0] + 1] if units[k][0] + 1 < len(lines) else "")
                  else "C") for k in range(lo, hi)]
        print("src/%-20s %2d units  (%d C, %d asm)  %s .. %s"
              % (part + ".c", hi - lo, kinds.count("C"), kinds.count("asm"),
                 units[lo][1], units[hi - 1][1]))


if __name__ == "__main__":
    main()
