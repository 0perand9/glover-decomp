#!/usr/bin/env python3
"""List local prototypes / externs in src/game/*.c that a header the file
already sees declares too, on a built tree: it reads build/src/game/X.i and
compares each top-level one-line declaration of the .c with the first
declaration of that name from include/, ahead of it.

EXACT: the same after dropping parameter names, `extern` and whitespace
(`struct T` == `T` where types.h says so; array bounds are kept): the local
line can go. DIFF: the same name with other types: leave it, or measure the
header's spelling with objcheck.

    python tools/dupdecls.py [ROOT]
"""
import glob
import os
import re
import sys

ROOT = sys.argv[1] if len(sys.argv) > 1 else os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
TAGS = {}
for m in re.finditer(r"^typedef\s+struct\s+(\w+)\s+(\w+)\s*;", open(os.path.join(ROOT, "include/types.h")).read(), re.M):
    TAGS[m.group(1)] = m.group(2)
DECL = re.compile(r"^(extern\s+)?(?!return\b|typedef\b|static\b)([A-Za-z_][\w\s\*]*?)\b(\w+)\s*"
                  r"(\((.*)\)|(?:\[[^\]]*\])*)\s*;\s*$")
QUALS = {"const", "volatile", "unsigned", "signed", "struct", "union", "register"}


def strip_comments(t):
    t = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), t, flags=re.S)
    return re.sub(r"//[^\n]*", "", t)


def norm_type(s):
    s = re.sub(r"\bstruct\s+(\w+)", lambda m: TAGS.get(m.group(1), "struct " + m.group(1)), s)
    s = re.sub(r"\s*\*\s*", " * ", s)
    return " ".join(s.split()).replace("* *", "**")


def norm_param(p):
    p = p.strip()
    if "(" in p:
        return None             # a function-pointer parameter: not compared
    if p in ("void", "...") or not p:
        return p
    toks = re.findall(r"\w+|\*|\[[^\]]*\]", p)
    words = [t for t in toks if re.match(r"\w", t) and t not in QUALS]
    last = len(toks) - 1
    while last > 0 and toks[last].startswith("["):
        last -= 1
    if len(words) >= 2 and re.match(r"\w", toks[last]):
        del toks[last]          # the parameter's name
    s = " ".join(" * " if t.startswith("[") else t for t in toks)
    return norm_type(s)


def parse(line):
    m = DECL.match(line.strip())
    if not m:
        return None
    ret, name, tail, params = m.group(2), m.group(3), m.group(4), m.group(5)
    if ret.strip() in ("", "else", "goto", "return") or name in ("if", "while", "for", "switch", "sizeof"):
        return None
    if tail.startswith("("):
        ps = [norm_param(p) for p in params.split(",")] if params.strip() else ["()"]
        if None in ps:
            return None
        return name, norm_type(ret) + " (" + ", ".join(ps) + ")"
    if not m.group(1):
        return None             # a definition, not an extern
    return name, norm_type(ret) + re.sub(r"\s+", "", tail)


def scan(cfile):
    stem = os.path.splitext(cfile)[0]
    ipath = os.path.join(ROOT, "build", stem + ".i")
    if not os.path.exists(ipath):
        return []
    srcmark = "build/%s.stripped.c" % stem
    hdr, out, cur, lineno, depth = {}, [], None, 0, 0
    for ln in strip_comments(open(ipath).read()).split("\n"):
        mm = re.match(r'^# (\d+) "([^"]+)"', ln)
        if mm:
            cur, lineno = mm.group(2), int(mm.group(1))
            continue
        here, lineno = lineno, lineno + 1
        if depth == 0:
            d = parse(ln)
            if d:
                name, sig = d
                if cur == srcmark and name in hdr:
                    h, hl, hs = hdr[name]
                    out.append(("EXACT" if hs == sig else "DIFF", "%s:%d" % (cfile, here), name, ln.strip(), h, hl))
                elif cur and cur.startswith(("include/", "lib/")):
                    hdr.setdefault(name, (cur, ln.strip(), sig))
        depth += ln.count("{") - ln.count("}")
    return out


for f in sorted(glob.glob(os.path.join(ROOT, "src/game/*.c"))):
    for kind, where, name, local, h, hl in scan(os.path.relpath(f, ROOT)):
        print("%s\t%s\t%s\t%s\t| %s: %s" % (kind, where, name, local, h, hl))
