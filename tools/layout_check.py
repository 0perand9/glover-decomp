#!/usr/bin/env python3
"""
Compare the layout with splat's view of glover.yaml.

linker_scripts/rom.ld is the link, and glover.yaml is what `make split`
disassembles by. They describe the same objects in the same order, kept by
hand in two places; this says where they disagree. After a yaml change (a new
TU carved, a boundary moved), `make split` writes splat's script to
build/splat/glover.ld, then:

    layout_check.py [--layout linker_scripts/rom.ld] [--splat build/splat/glover.ld]

Compared, per part of the main segment (.rodata, .text, .data, .bss): the
sequence of objects. Not compared: the gap rule and the linker debris, which
splat does not know, and the .bss ranges no C defines yet (splat's
main_bss*.bss.s fillers, the layout's src/bss_unowned.s pieces), which are
compared only as "a range here". splat's names for the objects that are
source now are mapped to their objects (glover.yaml names each segment by
its source's repository path, so asm/src/entry.s is src/entry.s, and
asm/data/<path>.data.s is the .data of <path>.s), and the layout's archive
members (build/lib/libgcc.a:udivdi3.o) to the objects they were built from
(tools/components.py). Exit status 1 on any difference.
"""
import argparse
import difflib
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import components  # noqa: E402

INPUT = re.compile(r"(build/\S+?\.o)\((\.[\w.]+)[^)]*\);")
MARK = re.compile(r"^\s*main_(RODATA|TEXT|DATA|BSS)_START\s*=\s*\.\s*;")


def splat_name(path):
    path = re.sub(r"^build/asm/data/(main_bss\w*)\.bss\.s\.o$", "<unowned .bss>", path)
    path = re.sub(r"^build/asm/data/(\S+)\.(?:data|rodata)\.s\.o$", r"build/\1.s.o", path)
    path = re.sub(r"^build/asm/(\S+)\.s\.o$", r"build/\1.s.o", path)
    return path


def layout_name(path, sec):
    if path == "build/src/linker_debris.s.o":
        return None
    if path == "build/src/bss_unowned.s.o":
        return "<unowned .bss>"
    return components.object_path(path)


def parts(path, rename):
    out, cur = {}, None
    for line in open(path):
        line = line.split("/*")[0]
        m = MARK.search(line)
        if m:
            cur = m.group(1)
            out[cur] = []
            continue
        if re.match(r"^\s*main_(RODATA|TEXT|DATA|BSS)_END\s*=\s*\.\s*;", line):
            cur = None
            continue
        if cur is None:
            continue
        for p, sec in INPUT.findall(line):
            n = rename(p, sec) if rename is layout_name else rename(p)
            if n is not None:
                out[cur].append(n)
    return out


def main():
    ap = argparse.ArgumentParser(description=__doc__.split("\n\n")[0])
    ap.add_argument("--layout", default="linker_scripts/rom.ld")
    ap.add_argument("--splat", default="build/splat/glover.ld")
    a = ap.parse_args()
    try:
        splat = parts(a.splat, splat_name)
    except OSError:
        print("layout_check: no %s; run `make split` first" % a.splat)
        return 2
    layout = parts(a.layout, layout_name)
    bad = 0
    for part in ("RODATA", "TEXT", "DATA", "BSS"):
        s, l = splat.get(part, []), layout.get(part, [])
        if s == l:
            print("layout_check: .%s: %d inputs, same order" % (part.lower(), len(l)))
            continue
        bad += 1
        print("layout_check: .%s differs (- glover.yaml via splat, + rom.ld):" % part.lower())
        for d in difflib.unified_diff(s, l, lineterm="", n=1):
            if not d.startswith(("---", "+++")):
                print("    " + d)
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
