#!/usr/bin/env python3
"""Give a game file the module headers it uses instead of the umbrellas.

RAN ONCE (refactor step 5, 2026-12-10) over every game file. `plan FILE`
still computes what a file needs from the current headers.

    include_files.py plan  [FILE...]    print each file's new includes, change nothing
    include_files.py apply [FILE...]    rewrite the files (default: every game file
                                        that includes an umbrella)

A file needs a module header when its code names anything the header
declares (a record, a #define, a prototype, a global), and a PR/ header when
it names an SDK type the old structs.h brought in. The headers go where
`#include "structs.h"` was; `#include "functions.h"` goes. `#include
"variables.h"` is replaced by the file's OWN header when the file defines
uninitialised globals between the two lines (levplat.c, levelcode.c: their
.bss blocks hold statics, so the header's externs must come after the block;
the .bss rule, notes/reconcile/var.py check), and dropped otherwise. A header
included at the top that would pull in the file's own header (an include
chain) is refused.
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import files as GF  # noqa: E402
import hparse  # noqa: E402

ROOT = GF.ROOT
INC = os.path.join(ROOT, "include")
UMBRELLAS = ("structs.h", "functions.h", "variables.h")
SDK_FROM_STRUCTS = ("PR/os_cont.h", "PR/os_thread.h", "PR/os_message.h", "PR/os_time.h", "PR/os_vi.h", "PR/sp.h")


def module_headers():
    """-> {header file: (set of names it declares, [headers it includes])}"""
    out = {}
    for fn in sorted(os.listdir(INC)):
        if not fn.endswith(".h") or fn in UMBRELLAS:
            continue
        t = open(os.path.join(INC, fn)).read()
        if fn != "types.h" and not re.search(r"^#include \"types\.h\"", t, re.M):
            continue            # libc and SDK-side headers (string.h, audiomgr.h, ...)
        names = set()
        code = hparse.strip_comments(t)
        for k, n, txt in hparse.items(t):
            if k == "decl" and n:
                names.add(n)
                m = re.search(r"\b(?:struct|union)\s+(\w+)\s*\{", hparse.strip_comments(txt))
                if m:
                    names.add(m.group(1))
        names |= set(re.findall(r"^\s*#\s*define\s+(\w+)", code, re.M))
        names.discard(re.sub(r"\W", "_", fn.upper()))
        incs = re.findall(r'^#include "([^"]+)"', t, re.M)
        # every record name used inside this header's record definitions:
        # code that reaches a member through a pointer needs the pointee's
        # definition, though it never names the type
        rec = set()
        for k, n, txt in hparse.items(t):
            c = hparse.strip_comments(txt)
            if k == "decl" and re.match(r"\s*(typedef\s+)?(struct|union)\b[^;]*\{", c):
                rec |= set(re.findall(r"[A-Za-z_]\w*", c[c.index("{"):]))
        out[fn] = (names, incs, rec)
    return out


def type_home(mods):
    """record name (typedef name and tag) -> the header that defines it"""
    home = {}
    for h in mods:
        if h == "types.h":
            continue
        for k, n, txt in hparse.items(open(os.path.join(INC, h)).read()):
            c = hparse.strip_comments(txt).strip()
            m = re.match(r"(?:typedef\s+)?(?:struct|union)\s+(\w+)?\s*\{", c)
            if k == "decl" and m:
                if m.group(1):
                    home[m.group(1)] = h
                if n:
                    home[n] = h
    for m in re.finditer(r"typedef\s+(?:struct|union)\s+(\w+)\s+(\w+)\s*;", open(os.path.join(INC, "types.h")).read()):
        if m.group(1) in home:
            home[m.group(2)] = home[m.group(1)]
    return home


def pointee_closure(heads, mods, home):
    """heads plus every header defining a record reachable from theirs."""
    out, todo = set(heads), list(heads)
    while todo:
        h = todo.pop()
        for n in mods.get(h, (set(), [], set()))[2]:
            d = home.get(n)
            if d and d not in out and d != "types.h":
                out.add(d)
                todo.append(d)
        for i in mods.get(h, (set(), [], set()))[1]:
            if i in mods and i not in out and i != "types.h":
                out.add(i)
                todo.append(i)
    return out


def sdk_names():
    out = {}
    for h in SDK_FROM_STRUCTS + ("PR/gbi.h",):
        t = hparse.strip_comments(open(os.path.join(INC, h)).read())
        for m in re.finditer(r"\}\s*(\w+)\s*;", t):
            out.setdefault(m.group(1), h)
        for m in re.finditer(r"typedef\s+[^;{}]*?(\w+)\s*;", t):
            out.setdefault(m.group(1), h)
        for m in re.finditer(r"^\s*#\s*define\s+(\w+)", t, re.M):
            out.setdefault(m.group(1), h)
        for m in re.finditer(r"\b(\w+)\s*\([^;{}]*\)\s*;", t):
            out.setdefault(m.group(1), h)
    return out


def closure(h, mods, seen=None):
    seen = set() if seen is None else seen
    for i in mods.get(h, (set(), [], set()))[1]:
        if i not in seen:
            seen.add(i)
            closure(i, mods, seen)
    return seen


def plan(path, mods, sdk):
    text = open(os.path.join(ROOT, path)).read()
    lines = text.split("\n")
    where = {u: next((i for i, l in enumerate(lines) if l.strip() == '#include "%s"' % u), None) for u in UMBRELLAS}
    if where["structs.h"] is None and where["functions.h"] is None and where["variables.h"] is None:
        return None
    code = hparse.strip_comments(text)
    code = re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', code)
    toks = set(re.findall(r"[A-Za-z_]\w*", code))
    me = GF.short(path) + ".h"
    need = [h for h, (names, incs, rec) in mods.items() if h != "types.h" and names & toks]
    need = sorted(pointee_closure(need, mods, type_home(mods)))
    # the file's own header goes late when it defines .bss between the lines
    late = None
    if me in need and where["variables.h"] is not None and where["structs.h"] is not None:
        sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
        import var as V
        objs = V.bss_objects(path) or []
        mine = [n for n, g in objs]
        body = lines[where["structs.h"] + 1:where["variables.h"]]
        statics = any(not g for n, g in objs)
        defined_between = statics and any(re.match(r"^(static\s+)?[A-Za-z_][\w \t\*]*\b%s\b\s*(\[[^\]]*\]\s*)*;" % re.escape(n), l)
                              for l in body for n in mine)
        if defined_between:
            late = me
            need.remove(me)
            for h in need:
                if me in pointee_closure([h], mods, type_home(mods)):
                    sys.exit("include_files: %s: %s includes %s, which must come after the .bss block" % (path, h, me))
    used_sdk = sorted(set(sdk[t] for t in toks if t in sdk))
    top = ['#include "types.h"'] + ['#include "%s"' % h for h in used_sdk] + ['#include "%s"' % h for h in need]
    return dict(where=where, top=top, late=late, lines=lines)


def apply(path, p):
    lines, where = p["lines"], p["where"]
    out = []
    first = min(i for i in where.values() if i is not None)
    for i, l in enumerate(lines):
        if i == first:
            out += p["top"]
        if i in (where["structs.h"], where["functions.h"]):
            continue
        if i == where["variables.h"]:
            if p["late"]:
                out.append('#include "%s"' % p["late"])
            continue
        out.append(l)
    open(os.path.join(ROOT, path), "w").write("\n".join(out))


def main(argv):
    if not argv or argv[0] not in ("plan", "apply"):
        sys.exit(__doc__)
    mods = module_headers()
    sdk = sdk_names()
    targets = argv[1:] or sorted(GF.game_files())
    for f in targets:
        p = plan(f, mods, sdk)
        if p is None:
            continue
        print("%s: %s%s" % (f, " ".join(x.split('"')[1] for x in p["top"]),
                            ("  | late: " + p["late"]) if p["late"] else ""))
        if argv[0] == "apply":
            apply(f, p)
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
