#!/usr/bin/env python3
"""Split include/structs.h, functions.h and variables.h into module headers.

RAN ONCE (refactor step 4, 2026-12-10); the three headers are gone. Kept for
the record of how the split was made, and for `route`, which answers where
a declaration a branch added to one of the old headers belongs now.

    split_headers.py plan          print where every declaration goes, change nothing
    split_headers.py write         write include/types.h and include/<module>.h, and
                                   turn the three old headers into umbrellas that
                                   include every module header
    split_headers.py route NAME    the module header NAME belongs in (for a
                                   declaration a branch added to an old header)

Every declaration moves VERBATIM, with the comment block above it, and keeps
its relative order inside its category (types, prototypes, globals), so a
defining file's .bss run stays one run in the order it defines it (the .bss
rule, notes/reconcile/var.py check). Where things go:

  types       tools/refactor/types.tsv (a curated owner per type, #define
              group and bare forward declaration)
  prototypes  the defining file: functions.h is already one section per file
  globals     the defining object (build/glover.map); a global no object
              defines yet goes to the game file that references it most
              (build/callgraph.json); the asset pack's D_B0xxxxxx to assets.h

include/types.h holds `typedef struct Tag Name;` for every tagged record, and
each definition becomes `struct Tag { ... };`: a module header then needs
another module's header only for a type it embeds BY VALUE (or an anonymous
typedef, which cannot be forward-declared). The generator refuses an include
cycle, a symbol in two headers, an unrouted declaration, and platCarry in any
header (its one call in actor.c must stay unprototyped: notes/REFACTOR_PLAN.md).
Needs a build (map, callgraph.json).
"""
import collections
import json
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import files as GF  # noqa: E402
import hparse  # noqa: E402

ROOT = GF.ROOT
INC = os.path.join(ROOT, "include")
NEVER_IN_A_HEADER = {"platCarry"}


# --- reading --------------------------------------------------------------------

Unit = collections.namedtuple("Unit", "kind key text")   # kind: type fwd pp proto var


def body_units(path, start_after, kinds):
    """Units of a header's body: each declaration (or run of #defines) with the
    comments and blank lines in front of it. -> (head text, [Unit], tail text)"""
    text = open(path).read()
    it = hparse.items(text)
    i = next(k for k, x in enumerate(it) if x[0] == "pp" and start_after in x[2]) + 1
    j = max(k for k, x in enumerate(it) if x[0] == "pp" and x[2].startswith("#endif"))
    head = "".join(x[2] for x in it[:i])
    tail = "".join(x[2] for x in it[j:])
    units, lead = [], []
    for k, name, t in it[i:j]:
        if k in ("comment", "blank"):
            lead.append(t)
            continue
        if k == "pp":
            m = re.match(r"\s*#\s*define\s+(\w+)", t)
            if not m:
                sys.exit("split_headers: unexpected %r in %s" % (t.strip(), path))
            if units and units[-1].kind == "pp" and not lead:
                u = units.pop()
                units.append(Unit("pp", u.key, u.text + t))
            else:
                units.append(Unit("pp", m.group(1), "".join(lead) + t))
            lead = []
            continue
        s = hparse.strip_comments(t).strip()
        if kinds == "types":
            kind = "fwd" if re.fullmatch(r"(struct|union)\s+\w+\s*;", s) else "type"
            key = ("struct:" + name) if kind == "fwd" else name
        else:
            kind, key = kinds, name
        units.append(Unit(kind, key, "".join(lead) + t))
        lead = []
    trailing = "".join(lead)
    return head, units, trailing + tail


def proto_sections(units):
    """functions.h: the file each prototype's section names."""
    out, cur = [], None
    for u in units:
        m = re.search(r"/\*\s*(src/\S+\.c)\s*\*/", u.text)
        if m:
            cur = m.group(1)
        elif re.search(r"/\*\s*not defined in C\s*\*/", u.text):
            cur = None
        out.append(cur)
    return out


def map_owners():
    """symbol -> object that defines it, from build/glover.map."""
    cur, owner = None, {}
    for ln in open(os.path.join(ROOT, "build", "glover.map")):
        m = re.match(r"^\s*(\.\S+)?\s+0x[0-9a-f]+\s+0x[0-9a-f]+\s+(build/\S+\.o)", ln)
        if m:
            cur = m.group(2)
            continue
        m = re.match(r"^\s+0x[0-9a-f]{8,16}\s+(\w+)\s*$", ln)
        if m and cur:
            owner.setdefault(m.group(1), cur)
    return owner


def reference_counts():
    """global name -> Counter(game file stem -> references), from callgraph.json."""
    cg = json.load(open(os.path.join(ROOT, "build", "callgraph.json")))
    names = cg["names"]
    out = collections.defaultdict(collections.Counter)
    for a, f in cg["functions"].items():
        if not GF.is_game(f["obj"] or ""):
            continue
        for k in f["refs"]:
            out[names.get(k, "D_" + k)][GF.short(f["obj"])] += 1
    return out


_texts = None


def text_refs(name):
    """Counter(game file stem -> occurrences of `name` in its code): for an
    address-only symbol the call graph does not attribute."""
    global _texts
    if _texts is None:
        _texts = {GF.short(p): strip_text(open(os.path.join(ROOT, p)).read()) for p in GF.game_files()}
    c = collections.Counter({f: len(re.findall(r"\b%s\b" % re.escape(name), t)) for f, t in _texts.items()})
    return +c


def definitions_in_c():
    """function name -> game file stem that defines it."""
    out = {}
    for p in GF.game_files():
        t = hparse.strip_comments(open(os.path.join(ROOT, p)).read())
        for m in re.finditer(r"^[A-Za-z_][\w \t\*]*?\b(\w+)\s*\([^;{]*\)\s*\{", t, re.M):
            out.setdefault(m.group(1), GF.short(p))
    return out


def sdk_types():
    """type name -> the PR/ header that defines it."""
    out = {}
    for h in sorted(os.listdir(os.path.join(INC, "PR"))):
        t = hparse.strip_comments(open(os.path.join(INC, "PR", h)).read())
        for m in re.finditer(r"\}\s*(\w+)\s*;", t):
            out.setdefault(m.group(1), "PR/" + h)
        for m in re.finditer(r"typedef\s+[^;{}]*?(\w+)\s*;", t):
            out.setdefault(m.group(1), "PR/" + h)
    return out


# --- routing ----------------------------------------------------------------------

def load_types_tsv():
    out = {}
    for ln in open(os.path.join(ROOT, "tools", "refactor", "types.tsv")):
        if ln.startswith("#") or not ln.strip():
            continue
        k, h = ln.rstrip("\n").split("\t")[:2]
        out[k] = h
    return out


def route_all():
    tt = load_types_tsv()
    _, sunits, _ = body_units(os.path.join(INC, "structs.h"), '"PR/sp.h"', "types")
    _, funits, _ = body_units(os.path.join(INC, "functions.h"), '"structs.h"', "proto")
    _, vunits, _ = body_units(os.path.join(INC, "variables.h"), '"structs.h"', "var")
    routed, problems = [], []
    prev = None
    for u in sunits:
        h = tt.get(u.key)
        if h is None and u.kind == "pp":
            h = prev
        if h is None:
            problems.append("type %s: not in types.tsv" % u.key)
        routed.append((h, u))
        prev = h
    defs = definitions_in_c()
    for sec, u in zip(proto_sections(funits), funits):
        h = defs.get(u.key) or (GF.short(sec) if sec else None)
        if h is None:
            problems.append("prototype %s: no defining file" % u.key)
        routed.append((h, u))
    owner = map_owners()
    refs = reference_counts()
    for u in vunits:
        o = owner.get(u.key)
        if u.key.startswith("D_B0") or (u.key.startswith("_") and "Segment" in u.key):
            h = "assets"
        elif o and GF.is_game(o):
            h = GF.short(o)
        elif refs.get(u.key):
            h = refs[u.key].most_common(1)[0][0]
        elif text_refs(u.key):
            h = text_refs(u.key).most_common(1)[0][0]
        else:
            h = None
            problems.append("global %s: no defining object and no game reference" % u.key)
        routed.append((h, u))
    for h, u in routed:
        if u.key in NEVER_IN_A_HEADER:
            problems.append("%s must not be declared in a header (notes/REFACTOR_PLAN.md)" % u.key)
    seen = collections.Counter((u.kind if u.kind != "fwd" else "fwd", u.key) for h, u in routed)
    for (k, n), c in seen.items():
        if c > 1:
            problems.append("%s %s declared %d times" % (k, n, c))
    return routed, problems


# --- types.h and the definitions ----------------------------------------------------

DEF_RE = re.compile(r"^(?P<lead>.*?)typedef\s+(?P<su>struct|union)\s+(?P<tag>\w+)\s*\{(?P<body>.*)\}\s*(?P<name>\w+)\s*;", re.S)


def forward_split(u):
    """A tagged `typedef struct Tag {...} Name;` -> (Tag, su, Name, new text
    `struct Tag {...};`), else None. Comments outside the braces are kept."""
    code = hparse.strip_comments(u.text)
    m = re.search(r"typedef\s+(struct|union)\s+(\w+)\s*\{", code)
    if not m:
        return None
    # find the real positions in the text (comments are kept)
    t = u.text
    tm = re.search(r"typedef(\s+)(struct|union)(\s+)(\w+)(\s*)\{", t)
    if not tm:
        return None
    # the closing "} Name;" of the definition: the last '}' followed by the name and ';'
    cm = None
    for cm in re.finditer(r"\}(\s*)(\w+)(\s*);", t):
        pass
    if cm is None or cm.group(2) != u.key:
        return None
    new = t[:tm.start()] + tm.group(2) + tm.group(3) + tm.group(4) + tm.group(5) + "{" + \
        t[tm.end():cm.start()] + "};" + t[cm.end():]
    return tm.group(4), tm.group(2), u.key, new


# --- dependencies -----------------------------------------------------------------

def strip_text(t):
    t = hparse.strip_comments(t)
    return re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', t)


def type_uses(u, typenames):
    """-> (by value, by pointer) sets of typenames the unit uses."""
    t = strip_text(u.text)
    if u.kind in ("pp", "fwd"):
        return set(), set()
    val, ptr = set(), set()
    for m in re.finditer(r"\b(struct\s+|union\s+)?([A-Za-z_]\w*)\b(\s*\*)?", t):
        n = m.group(2)
        if n in typenames and n != u.key:
            if m.group(1) and m.group(3):
                continue                      # struct Tag *: needs nothing
            (ptr if m.group(3) else val).add(n)
    if u.kind == "proto":
        # a prototype needs only the names; by-value parameters and returns are
        # still only declared here
        ptr |= val
        val = set()
    return val, ptr


def build(routed):
    stypes = [(h, u) for h, u in routed if u.kind in ("type", "fwd", "pp")]
    tagged, anon, newtext = {}, set(), {}
    for h, u in stypes:
        if u.kind != "type":
            continue
        fs = forward_split(u)
        if fs:
            tag, su, name, new = fs
            tagged[name] = (su, tag)
            newtext[id(u)] = new
        else:
            anon.add(u.key)
    typenames = set(u.key for h, u in stypes if u.kind == "type")
    home = {u.key: h for h, u in stypes if u.kind == "type"}
    sdk = sdk_types()
    mods = collections.OrderedDict()
    for h, u in routed:
        mods.setdefault(h, {"type": [], "proto": [], "var": [], "inc": set(), "sdk": set()})
        cat = "type" if u.kind in ("type", "fwd", "pp") else u.kind
        mods[h][cat].append(u)
        val, ptr = type_uses(u, typenames)
        need = set(val) | set(n for n in ptr if n in anon)
        if u.kind == "var":
            # a global of a record type: by value needs the definition only for
            # an array, but take it for any by-value global (simplest, and the
            # graph stays acyclic)
            pass
        for n in need:
            if home.get(n) and home[n] != h:
                mods[h]["inc"].add(home[n])
        t = strip_text(u.text)
        for n in set(re.findall(r"\b[A-Za-z_]\w*\b", t)):
            if n in sdk and n not in typenames:
                mods[h]["sdk"].add(sdk[n])
    # cycles
    graph = {h: m["inc"] for h, m in mods.items()}
    order, state, cyc = [], {}, []

    def visit(h, stack):
        if state.get(h) == 1:
            cyc.append(stack[stack.index(h):] + [h])
            return
        if state.get(h) == 2:
            return
        state[h] = 1
        for d in sorted(graph.get(h, ())):
            visit(d, stack + [h])
        state[h] = 2
        order.append(h)
    for h in mods:
        visit(h, [])
    return mods, tagged, newtext, order, cyc


# --- writing ---------------------------------------------------------------------

def guard(h):
    return re.sub(r"\W", "_", h.upper()) + "_H"


def describe(h):
    for r in GF.rows():
        if GF.short(r.new) == h:
            return "%s (%s): %s" % (r.new, r.subsystem, r.evidence)
    if h == "assets":
        return "the asset pack's symbols (build/assets_syms.ld defines them; no object owns them)"
    return None


def wrap(text, width=76, prefix=" * "):
    words, lines, cur = text.split(), [], ""
    for w in words:
        if len(cur) + len(w) + 1 > width - len(prefix):
            lines.append(cur)
            cur = w
        else:
            cur = (cur + " " + w).strip()
    if cur:
        lines.append(cur)
    return "\n".join(prefix + l for l in lines)


def write(routed, mods, tagged, newtext, order):
    written = []
    # types.h
    fwd = []
    for h, u in routed:
        if u.kind == "type" and u.key in tagged:
            su, tag = tagged[u.key]
            fwd.append("typedef %s %s %s;" % (su, tag, u.key))
    types_h = ["#ifndef TYPES_H", "#define TYPES_H", "",
               "/* The game's record types, declared ahead of their definitions.",
               " *",
               " * Each record is defined once, in the header of the module that owns it",
               " * (tools/refactor/types.tsv), as `struct Tag { ... };`; the typedef is",
               " * here. So a header or a file can name any record by pointer without",
               " * including its owner's header, and a module header includes another only",
               " * for a record it embeds by value. This cc1 rejects a repeated typedef,",
               " * which is why the typedefs are here and nowhere else.",
               " */", "", '#include "common.h"', ""] + fwd + ["", "#endif /* TYPES_H */", ""]
    open(os.path.join(INC, "types.h"), "w").write("\n".join(types_h))
    written.append("types.h")
    for h in order:
        m = mods[h]
        fn = "%s.h" % h
        if os.path.exists(os.path.join(INC, fn)) and fn not in GENERATED_BEFORE:
            sys.exit("split_headers: include/%s exists and is not generated" % fn)
        out = ["#ifndef %s" % guard(h), "#define %s" % guard(h), ""]
        d = describe(h)
        if d:
            out += ["/*", wrap(d.replace("*/", "* /").replace("/*", "/ *")), " */", ""]
        out.append('#include "types.h"')
        for s in sorted(m["sdk"]):
            out.append('#include "%s"' % s)
        for i in sorted(m["inc"]):
            out.append('#include "%s.h"' % i)
        out.append("")
        body = ""
        for cat in ("type", "proto", "var"):
            if not m[cat]:
                continue
            part = "".join(newtext.get(id(u), u.text) for u in m[cat])
            # functions.h's section markers: the header is the section now
            part = re.sub(r"(?m)^/\* (src/\S+\.c|not defined in C) \*/\n", "", part)
            body += part.strip("\n") + "\n\n"
        out.append(body.rstrip("\n"))
        out += ["", "#endif /* %s */" % guard(h), ""]
        open(os.path.join(INC, fn), "w").write("\n".join(out))
        written.append(fn)
    return written


GENERATED_BEFORE = set()


def umbrellas(order):
    """The three old headers keep their comments and include every module header."""
    incs = '#include "types.h"\n' + "".join('#include "%s.h"\n' % h for h in order)
    for name, after in (("structs.h", '"PR/sp.h"'), ("functions.h", '"structs.h"'), ("variables.h", '"structs.h"')):
        p = os.path.join(INC, name)
        text = open(p).read()
        it = hparse.items(text)
        i = next(k for k, x in enumerate(it) if x[0] == "pp" and after in x[2]) + 1
        j = max(k for k, x in enumerate(it) if x[0] == "pp" and x[2].startswith("#endif"))
        head = "".join(x[2] for x in it[:i])
        new = head.rstrip("\n") + "\n\n/* TRANSITIONAL (refactor step 4): every module header. Files will\n * include the module headers they use instead, and this header goes. */\n" + incs + "\n" + "".join(x[2] for x in it[j:])
        open(p, "w").write(new)


def main(argv):
    if not argv or argv[0] not in ("plan", "write", "route"):
        sys.exit(__doc__)
    if argv[0] == "route":
        import headers as HD
        f = HD.find(argv[1])
        if f:
            print(f[0])
            return 0
        h = HD.header_for_function(argv[1]) or HD.header_for_global(argv[1])
        if h:
            print(h)
            return 0
        print("%s: a record goes to its owner's header (tools/refactor/types.tsv); else say which" % argv[1])
        return 1
    routed, problems = route_all()
    if argv[0] == "route":
        for h, u in routed:
            if u.key == argv[1]:
                print("include/%s.h" % h)
                return 0
        print("not in the old headers: route by its defining file (files.tsv) or types.tsv")
        return 1
    mods, tagged, newtext, order, cyc = build(routed)
    for c in cyc:
        problems.append("include cycle: " + " -> ".join(c))
    if argv[0] == "plan":
        for h in order:
            m = mods[h]
            print("%-10s types %-3d protos %-3d globals %-3d includes %s %s" % (
                h, len(m["type"]), len(m["proto"]), len(m["var"]),
                " ".join(sorted(m["inc"])), " ".join(sorted(m["sdk"]))))
    for p in problems:
        print("PROBLEM: " + p)
    if problems:
        return 1
    if argv[0] == "write":
        w = write(routed, mods, tagged, newtext, order)
        umbrellas(order)
        print("split_headers: wrote %d headers: %s" % (len(w), " ".join(w)))
    return 0


if __name__ == "__main__":
    sys.exit(main(sys.argv[1:]))
