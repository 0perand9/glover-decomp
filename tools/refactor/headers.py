"""Where a declaration lives now that every module has its own header.

    header_for_file(path)       include/<module>.h of a game file
    header_for_function(name)   the header of the game file that defines it
    header_for_global(name)     the header of the object that defines it
                                (build/glover.map), else None
    find(name)                  (header, first line, last line) of its declaration
    put(header, name, text, kind)
                                add or replace a declaration in a header, in its
                                category (kind "proto" after the prototypes,
                                "var" among the globals in address order); the
                                header is created if the module had none
    ensure_include(path, header)
                                give a file the #include, in its include block

The reconcile tools (proto.py, var.py, ...) use these instead of writing one
fixed header. The rules for what may be in a header are in include/README.md.
"""
import os
import re

import files as GF
import hparse

ROOT = GF.ROOT
INC = os.path.join(ROOT, "include")


def header_for_file(path):
    return "include/%s.h" % GF.short(path)


def header_for_function(name):
    for p in GF.game_files():
        t = hparse.strip_comments(open(os.path.join(ROOT, p)).read())
        if re.search(r"^(?!static\b)[A-Za-z_][\w \t\*]*?\b%s\s*\([^;{]*\)\s*\{" % re.escape(name), t, re.M):
            return header_for_file(p)
    return None


def header_for_global(name):
    mp = os.path.join(ROOT, "build", "glover.map")
    if not os.path.exists(mp):
        return None
    cur = None
    for ln in open(mp):
        m = re.match(r"^\s*(\.\S+)?\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+(build/\S+\.o)", ln)
        if m:
            cur = m.group(2)
            continue
        m = re.match(r"^\s+0x[0-9a-f]{8,16}\s+(\w+)\s*$", ln)
        if m and m.group(1) == name:
            return header_for_file(cur) if cur and GF.is_game(cur) else None
    return None


def module_headers():
    out = []
    for fn in sorted(os.listdir(INC)):
        p = os.path.join(INC, fn)
        if fn.endswith(".h") and re.search(r'^#include "types\.h"', open(p).read(), re.M):
            out.append("include/" + fn)
    return out


def find(name):
    for h in module_headers() + ["include/types.h"]:
        t = open(os.path.join(ROOT, h)).read()
        pos = 0
        for k, n, txt in hparse.items(t):
            if k == "decl" and n == name:
                a = t[:pos].count("\n")
                return h, a, a + txt.count("\n") - (1 if txt.endswith("\n") else 0)
            pos += len(txt)
    return None


def _guard(header):
    return re.sub(r"\W", "_", os.path.basename(header)[:-2].upper()) + "_H"


def create(header):
    p = os.path.join(ROOT, header)
    if not os.path.exists(p):
        g = _guard(header)
        open(p, "w").write('#ifndef %s\n#define %s\n\n#include "types.h"\n\n#endif /* %s */\n' % (g, g, g))
    return p


def _addr(name):
    m = re.match(r"^D_([0-9A-Fa-f]{8})", name)
    return (0, int(m.group(1), 16), name) if m else (1, 0, name)


def put(header, name, text, kind, after=None):
    """Add (or replace) `text` (one or more lines, comment included, no
    trailing newline) as the declaration of `name` in `header`. `after`: put
    it directly behind that global's declaration (a .bss run stays one run in
    definition order)."""
    p = create(header)
    lines = open(p).read().split("\n")
    old = find(name)
    if old and old[0] == header:
        a, b = old[1], old[2]
        # its attached comment goes too: the new text carries the comment
        while a > 0 and lines[a - 1].strip() and not re.match(r"^(extern\b|[A-Za-z_].*\);|#)", lines[a - 1]):
            a -= 1
        lines[a:b + 1] = text.split("\n")
        open(p, "w").write("\n".join(lines))
        return
    end = max(i for i, l in enumerate(lines) if l.startswith("#endif"))
    start = max(i for i, l in enumerate(lines[:end]) if l.startswith("#include")) + 1
    is_var = [bool(re.match(r"^extern\b", l)) for l in lines]
    is_proto = [bool(re.match(r"^(?!extern\b|typedef\b|struct\b|union\b|#)[A-Za-z_].*\(.*\);", l)) for l in lines]
    if kind == "proto":
        protos = [i for i in range(start, end) if is_proto[i]]
        if protos:
            pos = protos[-1] + 1
        else:
            vars_ = [i for i in range(start, end) if is_var[i]]
            pos = vars_[0] if vars_ else end
            while pos > start and lines[pos - 1].strip() and not is_proto[pos - 1] and not lines[pos - 1].startswith("}"):
                pos -= 1        # in front of the comment block of the first global
        new = text.split("\n")
    elif after and find(after) and find(after)[0] == header:
        pos = find(after)[2] + 1
        new = text.split("\n")
    else:
        pos = None
        for i in range(start, end):
            m = is_var[i] and re.match(r"^extern\b.*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;", lines[i])
            if m and _addr(m.group(1)) > _addr(name):
                pos = i
                while pos > start and lines[pos - 1].strip() and not is_var[pos - 1] and not is_proto[pos - 1]:
                    pos -= 1
                break
        if pos is None:
            pos = end
            while pos > start and not lines[pos - 1].strip():
                pos -= 1
        new = text.split("\n")
    lines[pos:pos] = new
    out = []
    for l in lines:
        if not l.strip() and out and not out[-1].strip():
            continue
        out.append(l)
    end = max(i for i, l in enumerate(out) if l.startswith("#endif"))
    if out[end - 1].strip():
        out.insert(end, "")
    open(p, "w").write("\n".join(out))


def ensure_include(path, header):
    """Add `#include "<header>"` to a game file's include block (the one that
    includes types.h), keeping the module headers in order. A file's own
    header placed below its .bss block stays where it is."""
    p = os.path.join(ROOT, path)
    lines = open(p).read().split("\n")
    inc = '#include "%s"' % os.path.basename(header)
    if inc in lines:
        return False
    try:
        t = lines.index('#include "types.h"')
    except ValueError:
        return False
    j = t + 1
    while j < len(lines) and lines[j].startswith('#include "PR/'):
        j += 1
    while j < len(lines) and lines[j].startswith('#include "') and lines[j] < inc:
        j += 1
    lines[j:j] = [inc]
    open(p, "w").write("\n".join(lines))
    return True
