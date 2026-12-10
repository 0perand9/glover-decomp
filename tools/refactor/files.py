"""The game's source files: tools/refactor/files.tsv read once.

Every tool that needs to know which files are the game's, or which subsystem
a file belongs to, asks here instead of matching `code_XXXXXXXX`. The table
is the single source: a file renamed later is one row changed.

    rows()            -> [Row(old, new, subsystem, evidence)]
    game_files()      -> the game's C files as they are in the tree now
                         (repository-relative paths; new path, else old)
    subsystem(p)      -> subsystem of a file given as any spelling (old stem,
                         new stem, src path, build object path), else None
    resolve(p)        -> the file's current repository-relative path, else None
    short(p)          -> the stem a report prints (crc, actor, ...)
    is_game(p)        -> subsystem(p) is a game subsystem (not "sdk")

A row whose subsystem is "sdk" (libaudio's copy.c) is kept for the history
mapping only: that file is not the game's.
"""
import collections
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import components  # noqa: E402

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
TABLE = os.path.join(ROOT, "tools", "refactor", "files.tsv")

Row = collections.namedtuple("Row", "old new subsystem evidence")
_rows = None


def rows():
    global _rows
    if _rows is None:
        _rows = []
        for ln in open(TABLE):
            if not ln.strip() or ln.startswith("#"):
                continue
            f = ln.rstrip("\n").split("\t")
            _rows.append(Row(f[0], f[1], f[2], f[3] if len(f) > 3 else ""))
    return _rows


def _old_path(r):
    return "src/%s.c" % r.old


def _key(p):
    """Every spelling of a file -> a lookup key: the path relative to src/
    without '.c'/'.c.o', or a bare stem. A library object named as an
    archive member (build/lib/libsn.a(libsn.o)) is read back to its object
    first (tools/components.py)."""
    p = (p or "").replace(os.sep, "/")
    if os.path.isabs(p):
        p = os.path.relpath(p, ROOT).replace(os.sep, "/")
    p = components.object_path(p)
    p = re.sub(r"^build/", "", p)
    p = re.sub(r"\.c(\.o)?$", "", p)
    p = re.sub(r"^src/", "", p)
    return p


_index = None


def _lookup(p):
    global _index
    if _index is None:
        _index = {}
        for r in rows():
            new = _key(r.new)
            for k in (r.old, new):
                _index[k] = r
            _index.setdefault(new.split("/")[-1], r)
    k = _key(p)
    r = _index.get(k)
    if r is None and "/" in k:
        # A path the file no longer has (src/audio/audiomgr.c, which moved
        # to lib/audiodrv/src/ with the libraries, notes/LIBRARIES.md, and
        # is still the scope a names table records): the row of that stem,
        # if the stem names exactly one row.
        stem = k.split("/")[-1]
        hits = [x for x in rows() if os.path.basename(x.new)[:-2] == stem]
        r = hits[0] if len(hits) == 1 else None
    return r


def current(r):
    return r.new if os.path.exists(os.path.join(ROOT, r.new)) else _old_path(r)


def resolve(p):
    r = _lookup(p)
    return current(r) if r else None


def subsystem(p):
    r = _lookup(p)
    return r.subsystem if r else None


def is_game(p):
    s = subsystem(p)
    return bool(s) and s != "sdk"


def short(p):
    r = _lookup(p)
    if not r:
        return os.path.basename(p or "").split(".")[0]
    return os.path.basename(current(r))[:-2]


def game_files():
    return [current(r) for r in rows() if r.subsystem != "sdk"]


def subsystems():
    out = collections.OrderedDict()
    for r in rows():
        out.setdefault(r.subsystem, []).append(r)
    return out


def markdown():
    out = ["# The game's source files: old name -> new name",
           "",
           "Generated from tools/refactor/files.tsv by `python tools/refactor/files.py md`;",
           "do not edit by hand. Until 2026-12-10 every game file was named after its",
           "first address (src/code_XXXXXXXX.c). Notes written before then use those",
           "names; this is the key. The evidence for each name is in the table.",
           "",
           "| old | new | subsystem | why this name |",
           "|---|---|---|---|"]
    for r in rows():
        out.append("| %s | %s | %s | %s |" % ("src/%s.c" % r.old, r.new, r.subsystem, r.evidence.replace("|", "\\|")))
    return "\n".join(out) + "\n"


if __name__ == "__main__":
    import sys
    if sys.argv[1:] == ["md"]:
        open(os.path.join(ROOT, "notes", "FILES.md"), "w").write(markdown())
        print("files: notes/FILES.md written")
        sys.exit(0)
    for r in rows():
        print("%-14s %-24s %-9s %s" % (r.old, current(r), r.subsystem, "ok" if os.path.exists(os.path.join(ROOT, current(r))) else "MISSING"))
