#!/usr/bin/env python3
"""
The subsystem ownership map for the naming pass (notes/CALL_TREE.md).

    owners.py              write notes/names/OWNERS.md (needs build/callgraph.json,
                           i.e. a linked build and tools/callgraph.py build)
    owners.py who NAME     the owner of one global, struct or function

Every game source file belongs to exactly one subsystem (FILES below, decided
by hand from the call tree). Shared things get ONE owner each, mechanically:

- a function: its file's subsystem.
- a global defined in a C file: that file's subsystem. A global still in an
  asm/data blob: the subsystem whose functions reach it most often (the
  instruction-level references tools/callgraph.py records), ties to the
  subsystem listed first in ORDER.
- a type in a module header (include/): an entry in TYPE_OWNER if there is one, else
  the subsystem whose files mention the type name most often in code.

A phase-2 agent renames only what its subsystem owns. Using a name another
subsystem owns is fine; renaming it is that owner's job (or a request to it).
"""
import collections
import glob
import json
import os
import re
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
CG = os.path.join(ROOT, "build", "callgraph.json")
OUT = os.path.join(ROOT, "notes", "names", "OWNERS.md")

ORDER = ["core", "render", "player", "physics", "enemies", "world", "flow", "frontend", "audio"]

sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (tools/refactor/files.tsv: file -> subsystem)

FILES = {GF.short(r.new): r.subsystem for r in GF.rows() if r.subsystem != "sdk"}

# Types whose owner is not the file that mentions them most: the vocabulary
# every subsystem shares, and records whose maker is elsewhere.
TYPE_OWNER = {
    "Vec3f": "core", "Quat": "core", "MtxF": "core", "Box": "core", "MtxStack": "core",
    "GameState": "flow", "HiScore": "core", "SaveSlot": "core", "Jalloc": "core",
    "Actor": "physics", "ActorList": "physics", "ActBeh": "physics", "ActStats": "physics",
    "ActShad": "render", "ActAnim": "render",
    "Camera": "render", "Pad190": "player",
    "Plat": "world", "PlatList": "world",
    "Spr": "frontend", "SprList": "frontend", "Src": "render", "TextEntry": "frontend",
}


def subsystem_of(obj):
    s = GF.subsystem(obj) if obj and re.search(r"\.c(\.o)?$", obj) else None
    return s if s != "sdk" else None


def blank(text):
    text = re.sub(r"/\*.*?\*/", lambda m: re.sub(r"[^\n]", " ", m.group(0)), text, flags=re.S)
    text = re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', text)
    return text


def compute():
    cg = json.load(open(CG))
    F = cg["functions"]
    names = cg["names"]
    funcs = {}
    for a, f in F.items():
        s = subsystem_of(f["obj"])
        if s:
            funcs[f["name"]] = (s, f["obj"])
    # globals: definitions in C, else references
    defined = {}
    for path in [os.path.join(ROOT, p) for p in GF.game_files()]:
        s = subsystem_of(path)
        t = blank(open(path).read())
        for m in re.finditer(r"^(?!extern|typedef|static\s+__inline|#)[A-Za-z_][\w \t\*]*?\b(\w+)\s*(?:\[[^\]]*\])*\s*(?:=|;)",
                             t, re.M):
            n = m.group(1)
            if n in ("void", "return", "break", "continue"):
                continue
            defined.setdefault(n, (s, os.path.relpath(path, ROOT)))
    refs = collections.defaultdict(collections.Counter)
    for a, f in F.items():
        s = subsystem_of(f["obj"])
        if not s:
            continue
        for k in f["refs"]:
            refs[k][s] += 1
    import bisect
    rg = sorted((int(r[0], 16), r[1], r[3], r[2]) for r in cg["ranges"])
    starts = [r[0] for r in rg]

    def sdk(k):
        a = int(k, 16)
        i = bisect.bisect_right(starts, a) - 1
        if i >= 0 and rg[i][0] <= a < rg[i][0] + rg[i][1]:
            o = rg[i][2]
            if subsystem_of(o):
                return False
            # the libraries (notes/LIBRARIES.md) but the IDO audio driver,
            # and SN's linker debris
            return o.startswith(("lib/libultra/", "lib/libgcc/", "lib/ucode/", "lib/libsn/",
                                 "src/linker_debris"))
        return False
    def kind(k):
        a = int(k, 16)
        i = bisect.bisect_right(starts, a) - 1
        return rg[i][3] if i >= 0 and rg[i][0] <= a < rg[i][0] + rg[i][1] else None
    gl = {}
    for k, cnt in refs.items():
        n = names.get(k, "D_" + k)
        if n.startswith(("jtbl_", ".")) or n in funcs:
            continue
        if kind(k) == "rodata":
            continue
        if sdk(k):
            gl[n] = ("sdk", "SDK object's data: never renamed", cnt)
        elif n in defined:
            gl[n] = (defined[n][0], "defined in " + defined[n][1], cnt)
        else:
            best = sorted(cnt.items(), key=lambda kv: (-kv[1], ORDER.index(kv[0])))[0][0]
            gl[n] = (best, "most references", cnt)
    # types
    # the game's shared types: the typedefs in include/types.h and the
    # anonymous ones in the module headers (include/*.h that include types.h)
    types = set(re.findall(r"^typedef\s+(?:struct|union)\s+\w+\s+(\w+)\s*;",
                           open(os.path.join(ROOT, "include", "types.h")).read(), re.M))
    for hp in glob.glob(os.path.join(ROOT, "include", "*.h")):
        hdr = open(hp).read()
        if re.search(r'^#include "types\.h"', hdr, re.M):
            types |= set(re.findall(r"^\}\s*(\w+)\s*;", hdr, re.M))
    types = sorted(types)
    texts = {p: blank(open(p).read()) for p in [os.path.join(ROOT, p) for p in GF.game_files()]}
    ty = {}
    for t in types:
        cnt = collections.Counter()
        for p, x in texts.items():
            c = len(re.findall(r"\b%s\b" % re.escape(t), x))
            if c:
                cnt[subsystem_of(p)] += c
        if t in TYPE_OWNER:
            ty[t] = (TYPE_OWNER[t], "assigned", cnt)
        elif cnt:
            best = sorted(cnt.items(), key=lambda kv: (-kv[1], ORDER.index(kv[0])))[0][0]
            ty[t] = (best, "most mentions", cnt)
        else:
            ty[t] = ("core", "unused in game code", cnt)
    return funcs, gl, ty


def fmt_cnt(cnt):
    return " ".join("%s:%d" % kv for kv in sorted(cnt.items(), key=lambda kv: (-kv[1], ORDER.index(kv[0]))))


def write(funcs, gl, ty):
    out = ["# Ownership map (generated by tools/owners.py; do not edit by hand)", "",
           "Each subsystem's phase-2 agent renames only what it owns. The rules are in",
           "tools/owners.py's docstring; the subsystems and their files in",
           "notes/CALL_TREE.md, \"Subsystems\". Regenerate after a batch of renames:",
           "`python tools/callgraph.py build && python tools/owners.py`.", ""]
    out.append("## Files")
    out.append("")
    out.append("| subsystem | files | functions |")
    out.append("|---|---|---|")
    per = collections.Counter(s for s, o in funcs.values())
    for s in ORDER:
        fs = sorted(f for f, x in FILES.items() if x == s)
        out.append("| %s | %s | %d |" % (s, ", ".join(fs), per[s]))
    out += ["", "## Types in the module headers (include/)", "", "| type | owner | why | mentions |", "|---|---|---|---|"]
    for t in sorted(ty):
        s, why, cnt = ty[t]
        out.append("| %s | %s | %s | %s |" % (t, s, why, fmt_cnt(cnt)))
    out += ["", "## Globals the game's code reaches", "",
            "(.data and .bss only: .rodata literals and strings are not named.)", "",
            "| global | owner | why | references by subsystem |", "|---|---|---|---|"]
    for n in sorted(gl):
        s, why, cnt = gl[n]
        out.append("| %s | %s | %s | %s |" % (n, s, why, fmt_cnt(cnt)))
    out.append("")
    open(OUT, "w").write("\n".join(out))
    print("owners: %d types, %d globals -> %s" % (len(ty), len(gl), os.path.relpath(OUT, ROOT)))


def main(argv):
    if not os.path.exists(CG):
        sys.exit("owners: run tools/callgraph.py build first")
    funcs, gl, ty = compute()
    if argv and argv[0] == "who":
        n = argv[1]
        for tab, what in ((funcs, "function"), (gl, "global"), (ty, "type")):
            if n in tab:
                print("%s %s: %s" % (what, n, tab[n][0] if what != "function" else "%s (%s)" % tab[n]))
                return
        sys.exit("owners: %s is not a game function, global or shared type" % n)
    write(funcs, gl, ty)


if __name__ == "__main__":
    main(sys.argv[1:])
