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
- a type in include/structs.h: an entry in TYPE_OWNER if there is one, else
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

FILES = {
    # core: boot, threads, main loop, scheduler, profiler, memory, ROM loading,
    # decompression, CRC, save, maths, SN debugger client
    "code_8010C920": "core", "code_80139D70": "core", "code_8017F25C": "core",
    "code_801802E0": "core", "code_8013FBC0": "core", "code_8012C2B0": "core",
    "code_80139C40": "core", "code_80132940": "core", "code_80147000": "core",
    "code_801D41D0": "core", "code_801DDE20": "core", "code_801E5840": "core",
    # render: models and their drawing, object and texture banks, lights,
    # animation player, camera, footprints/shadows, particles
    "code_801425D0": "render", "code_80150110": "render", "code_8014F400": "render",
    "code_80188F90": "render", "code_80133900": "render", "code_80162BE0": "render",
    "code_801A6820": "render", "code_801B4010": "render", "code_801B6370": "render",
    # player: Glover and the controller layer that drives him
    "code_80165340": "player", "code_80133E60": "player",
    # physics: the actor layer, collision, the ball
    "code_8015C350": "physics", "code_80155B90": "physics", "code_801AE510": "physics",
    # enemies: roster and instancing, AI instructions, behaviours, projectiles
    "code_80191120": "enemies", "code_80197360": "enemies", "code_8019A990": "enemies",
    "code_801A8E30": "enemies",
    # world: the level file parser and the level objects
    "code_80182090": "world", "code_80179810": "world", "code_8011AB30": "world",
    "code_8018A9D0": "world", "code_8018B310": "world", "code_8018E380": "world",
    "code_8018E660": "world", "code_801B7B40": "world",
    # flow: the game-mode screens and level flow, per-level code, sequences,
    # cheats, debug tools
    "code_8011C7F0": "flow", "code_8012C5E0": "flow", "code_8012ACC0": "flow",
    "code_801BB710": "flow", "code_80180A80": "flow",
    # frontend: menus, HUD and 2D screen objects, text, the game's messages
    "code_8010E0D0": "frontend", "code_80110520": "frontend", "code_80112830": "frontend",
    "code_80114740": "frontend", "code_80117020": "frontend", "code_80118B70": "frontend",
    "code_8014A5C0": "frontend", "code_80145680": "frontend", "code_801EAB30": "frontend",
    # audio, game side: sound glue, the IDO sequencer, audio manager, synth
    # set-up, sound tables
    "code_801779C0": "audio", "code_801326F0": "audio", "code_801BF800": "audio",
    "code_801C2C10": "audio", "code_801C3710": "audio", "code_801E7760": "audio",
    "copy": "audio",
}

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
    m = re.search(r"(code_[0-9A-F]{8}|copy)\.c$", obj or "")
    return FILES.get(m.group(1)) if m else None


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
    for path in glob.glob(os.path.join(ROOT, "src", "code_*.c")):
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
            return o.startswith(("src/libultra", "src/libaudio", "src/sp/", "src/libgcc", "src/rsp", "rsp/",
                                 "asm/libultra", "asm/data/libultra", "sn/", "src/sn"))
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
    hdr = open(os.path.join(ROOT, "include", "structs.h")).read()
    types = sorted(set(re.findall(r"^\}\s*(\w+)\s*;", hdr, re.M)) |
                   set(re.findall(r"^typedef\s+struct\s+\w*\s*\w*\s*\{?", hdr, re.M) and
                       re.findall(r"^typedef\s+(?:struct|union)\s+(\w+)\s*;", hdr, re.M)))
    texts = {p: blank(open(p).read()) for p in glob.glob(os.path.join(ROOT, "src", "code_*.c"))}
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
    return " ".join("%s:%d" % kv for kv in sorted(cnt.items(), key=lambda kv: -kv[1]))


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
    out += ["", "## Types in include/structs.h", "", "| type | owner | why | mentions |", "|---|---|---|---|"]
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
