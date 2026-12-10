#!/usr/bin/env python3
"""Rename the game's source files as tools/refactor/files.tsv says.

    apply_renames.py build      git mv every file not at its new path yet, and
                                rewrite the build's references to it: the
                                paths in Makefile, lib/*/Makefile and
                                linker_scripts/rom.ld (a library object's
                                archive member name there too),
                                the segment names in glover.yaml, the keys of
                                notes/reconcile/objcheck.baseline (values kept:
                                `make objcheck` then proves every moved object
                                links to the same bytes)
    apply_renames.py text FILE...
                                rewrite mentions in comments and documents:
                                build/src/OLD.c.o, src/OLD.c, OLD.c, bare OLD
                                (see REWRITE below); never inside a notes/ path

Works from any old/new pair, so a later rename is one row in files.tsv and one
run of `build` then `text` (an old name that is no longer current is mapped to
the current one).
"""
import glob
import json
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import files as GF  # noqa: E402
sys.path.insert(0, os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
import components  # noqa: E402

ROOT = GF.ROOT


def pairs():
    """-> [(old repo path, new repo path)] for rows whose file is not at its
    new path. The old path is wherever the file is now."""
    out = []
    for r in GF.rows():
        old = "src/%s.c" % r.old
        if os.path.exists(os.path.join(ROOT, r.new)):
            continue
        if not os.path.exists(os.path.join(ROOT, old)):
            sys.exit("apply_renames: neither %s nor %s exists" % (old, r.new))
        out.append((old, r.new))
    return out


def seg(path):
    """src/game/crc.c -> src/game/crc (a glover.yaml segment name: the
    repository path without the extension, src_path being the root)."""
    return path[:-2]


def rewrite(path, fn):
    p = os.path.join(ROOT, path)
    t = open(p).read()
    n = fn(t)
    if n != t:
        open(p, "w").write(n)
        return True
    return False


def cmd_build():
    ps = pairs()
    if not ps:
        print("apply_renames: every file is at its new path")
        return 0
    for old, new in ps:
        os.makedirs(os.path.dirname(os.path.join(ROOT, new)), exist_ok=True)
        subprocess.run(["git", "mv", old, new], cwd=ROOT, check=True)
    path_re = {old: re.compile(r"(?<![\w/.])((?:build/)?)" + re.escape(old) + r"(?![\w])") for old, new in ps}

    def paths(t):
        for old, new in ps:
            t = path_re[old].sub(lambda m: m.group(1) + new, t)
        return t
    lib_makefiles = sorted(os.path.relpath(p, ROOT) for p in glob.glob(os.path.join(ROOT, "lib", "*", "Makefile")))
    for f in ["Makefile", "linker_scripts/rom.ld"] + lib_makefiles:
        rewrite(f, paths)

    # a library object is an archive member in the layout, named by its stem
    # (tools/components.py): build/lib/libultra_d.a:old.o -> :new.o
    def members(t):
        for old, new in ps:
            a, b = components.layout_spec("build/%s.o" % old), components.layout_spec("build/%s.o" % new)
            if a != "build/%s.o" % old:
                t = re.sub(re.escape(a) + r"(?=\()", b, t)
        return t
    rewrite("linker_scripts/rom.ld", members)

    # glover.yaml: segment names only, never in a comment
    def yaml(t):
        out = []
        for ln in t.split("\n"):
            code, hash_, com = ln.partition("#")
            for old, new in ps:
                o = seg(old)
                code = re.sub(r"(\[\s*0x[0-9A-Fa-f]+\s*,\s*[.\w]+\s*,\s*)" + re.escape(o) + r"(\s*[\],])",
                              lambda m: m.group(1) + seg(new) + m.group(2), code)
                code = re.sub(r"(\bname:\s*)" + re.escape(o) + r"(\s*[},])",
                              lambda m: m.group(1) + seg(new) + m.group(2), code)
            out.append(code + hash_ + com)
        return "\n".join(out)
    rewrite("glover.yaml", yaml)

    # the objcheck baseline: keys follow the objects, digests stay
    bp = os.path.join(ROOT, "notes", "reconcile", "objcheck.baseline")
    base = json.load(open(bp))
    keymap = {"build/%s.o" % old: "build/%s.o" % new for old, new in ps}
    base = {keymap.get(k, k): v for k, v in base.items()}
    with open(bp, "w") as f:
        json.dump(base, f, indent=0, sort_keys=True)
        f.write("\n")
    print("apply_renames: %d files moved; Makefile, rom.ld, glover.yaml, objcheck.baseline keys rewritten" % len(ps))
    return 0


# --- comments and documents ---------------------------------------------------

def text_rules():
    """[(regex, replacement)] for every row: every old stem ever used maps to
    the file's CURRENT path."""
    rules = []
    for r in GF.rows():
        cur = GF.current(r)
        base = os.path.basename(cur)
        stem = re.escape(r.old)
        # build/src/OLD.c.o and src/OLD.c: full paths (not inside notes/ paths)
        rules.append((re.compile(r"(?<![\w/.])build/src/%s\.c\.o\b" % stem), "build/%s.o" % cur))
        rules.append((re.compile(r"(?<![\w/.])src/%s\.c\b" % stem), cur))
        # OLD.c and a bare OLD (prose): the new file name
        rules.append((re.compile(r"(?<![\w/.])%s\.c\b" % stem), base))
        if r.old != "copy":    # "copy" is an English word: only its spelled-out paths change
            rules.append((re.compile(r"(?<![\w/.])%s\b(?!/|\.md|_)" % stem), base))
    return rules


def cmd_text(paths):
    rules = text_rules()
    changed = 0
    for path in paths:
        def fn(t):
            for rx, rep in rules:
                t = rx.sub(rep, t)
            return t
        if rewrite(path, fn):
            changed += 1
    print("apply_renames: %d of %d files rewritten" % (changed, len(paths)))
    return 0


def main(argv):
    if argv[:1] == ["build"]:
        return cmd_build()
    if argv[:1] == ["text"] and argv[1:]:
        return cmd_text(argv[1:])
    sys.exit(__doc__)


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
