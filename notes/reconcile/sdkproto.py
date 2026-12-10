#!/usr/bin/env python3
"""
SDK functions the game's files declare for themselves: take the local
declarations out, so that every file sees the prototype in lib/libultra/include/PR/, and
prove no object changed.

    sdkproto.py NAME [NAME ...]

The prototypes must already be in headers under lib/libultra/include/PR/ that
include/structs.h includes (each is the definition's own first line; this
tool does not write them). All the names go in one run, because a header
prototype and a different local declaration do not compile side by side: the
local declarations of every NAME are deleted from the game files, `make
objcheck` is run, and a file whose object differs gets one declaration back, under a comment starting `/* PROTOTYPE EXCEPTION`, with
`#define LOCAL_PROTOTYPE_<NAME>` ahead of its includes; the header's
prototype is then wrapped in `#ifndef LOCAL_PROTOTYPE_<NAME>`. A "differs" is
measured twice, the second time from a clean object (proto.confirm_differs).

Held files (proto.FROZEN) are not touched. A held file whose own declaration
conflicts with the header's does not compile; the tool reports it and that
function's prototype has to come out of the header until the file is free.

Nothing is committed. Run inside the project's nix-shell, from the root.
"""
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proto as P

ROOT = P.ROOT


def header_of(name):
    for h in sorted(glob.glob(os.path.join(ROOT, "lib", "libultra", "include", "PR", "*.h"))):
        for i, ln in enumerate(open(h).read().split("\n")):
            if re.match(r"^[A-Za-z_][^;(]*[\s\*]%s\(.*\);" % re.escape(name), ln):
                return h, i
    return None, None


def guard(name):
    h, i = header_of(name)
    lines = open(h).read().split("\n")
    if i > 0 and lines[i - 1].startswith("#ifndef LOCAL_PROTOTYPE_"):
        return
    lines[i:i + 1] = ["#ifndef LOCAL_PROTOTYPE_%s" % name, lines[i], "#endif"]
    open(h, "w").write("\n".join(lines))


def remove(f, name):
    """Delete FILE's declarations of NAME. -> the declarations' text, or None."""
    _, dd = P.find(f, name)
    if not dd:
        return None
    path = os.path.join(ROOT, f)
    lines = open(path).read().split("\n")
    for (a, b, text, trailing) in reversed(dd):
        if trailing:
            lines[a:b + 1] = [trailing]
        else:
            del lines[a:b + 1]
    open(path, "w").write("\n".join(lines))
    return [d[2] for d in dd]


def keep(f, name, decls):
    """Give FILE its own declaration of NAME back, marked, and guard the header's."""
    h, i = header_of(name)
    canon = open(h).read().split("\n")[i]
    path = os.path.join(ROOT, f)
    lines = open(path).read().split("\n")
    # behind the include block (the one with types.h; a file's own header
    # placed below its .bss block counts as part of it)
    inc = max(k for k, l in enumerate(lines) if l.startswith('#include "'))
    block = ["", "/* PROTOTYPE EXCEPTION: %s is defined in the SDK as" % name,
             " * `%s` (%s)." % (canon.split(";")[0].strip(), os.path.relpath(h, ROOT)),
             " * Measured twice, the second time from a clean object: with that prototype",
             " * in scope this file's object differs. It keeps the declaration below. */"] + decls
    lines[inc + 1:inc + 1] = block
    first = next(k for k, l in enumerate(lines) if l.startswith('#include "common.h"'))
    lines[first:first] = ["#define LOCAL_PROTOTYPE_%s" % name]
    open(path, "w").write("\n".join(lines))
    guard(name)


def main():
    names = sys.argv[1:]
    missing = [n for n in names if header_of(n)[0] is None]
    if missing:
        raise SystemExit("no prototype under lib/libultra/include/PR/ for: " + ", ".join(missing))
    removed = {}                      # file -> {name: [declaration text]}
    for f in P.game_files():
        if f in P.FROZEN:
            continue
        for n in names:
            dd = remove(f, n)
            if dd:
                removed.setdefault(f, {})[n] = dd
    for f in sorted(removed):
        print("removed  %s: %s" % (f, ", ".join(sorted(removed[f]))))
    rc, log = P.make("objcheck")
    errs = P.compile_errors(log)
    if errs:
        print("DOES NOT COMPILE (tree left as it is, for a fix by hand):")
        for e in errs:
            print("  " + e.strip()[:170])
        return 1
    if rc != 0 and P.differing(log):
        rc, log = P.confirm_differs(log)
    if rc == 0:
        print("objcheck: every object identical")
        return 0
    # which declaration does a differing file need back? one at a time
    for obj in P.differing(log):
        f = obj.replace("build/", "").replace(".c.o", ".c")
        if f not in removed:
            print("DIFFERS  %s, and no declaration was removed from it" % f)
            continue
        base = open(os.path.join(ROOT, f)).read()
        hdrs = {h: open(h).read() for h in glob.glob(os.path.join(ROOT, "lib", "libultra", "include", "PR", "*.h"))}
        found = False
        for n in sorted(removed[f]):
            keep(f, n, removed[f][n])
            rc2, log2 = P.make("objcheck")
            if obj not in P.differing(log2) and not P.compile_errors(log2):
                print("KEPT     %s: %s  (%s)" % (f, n, removed[f][n][0]))
                found = True
                break
            open(os.path.join(ROOT, f), "w").write(base)
            for h, t in hdrs.items():
                open(h, "w").write(t)
        if not found:
            print("DIFFERS  %s: no single declaration restores it; by hand" % f)
    rc, log = P.make("objcheck")
    print("objcheck: %s" % ("every object identical" if rc == 0 else "FAIL " + ", ".join(P.differing(log))))
    return rc


if __name__ == "__main__":
    sys.exit(main())
