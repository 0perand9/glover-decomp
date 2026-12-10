#!/usr/bin/env python3
"""
Bring one file's use of a type into line with the shared definition in
a module header (include/). Edits the file only; `make objcheck` is the judge.

    retype.py members FILE Type
        the members of FILE's own Type that its code reaches, with counts
    retype.py adopt FILE Local [--as Shared] [--map old=new,old=new] [--keep-def]
        rename the members the shared definition spells differently (type-aware:
        only accesses whose left side has that struct type), rename the type
        Local -> Shared everywhere in the file, and delete FILE's own definition
        of it (printed, so that a comment worth keeping can go to the header)
    retype.py drop FILE Name
        delete FILE's definition of Name only
    retype.py fit FILE Local Shared        (fit-dry: report, change nothing)
        for a type whose layouts were merged: map every member FILE's code
        reaches onto the shared struct BY OFFSET (so `unk38` becomes `pos.y`
        where the shared struct has a Vec3f at 0x34), then rename, delete the
        local definition and rename the type. A member with no counterpart of
        the same shape is a PROBLEM and nothing is changed. Where the shared
        struct points to a sub-object whose tag the header leaves incomplete,
        FILE's own type for that offset is given the tag, so it completes it.

Member accesses are found by parsing the preprocessed file, so a member name
that several structs share (unk00, next) is renamed only where the object is
of the type in question. An access the tool cannot place in the source text
(one produced by a macro) is reported and left.

Needs pycparser and cpp (same shell as inventory.py).
"""
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inventory as I
import proto as P

ROOT = I.ROOT
# a member access: `.name` or `->name` (not the `.` of a number like 1.f)
ACCESS = re.compile(r"(?<![0-9])(?:\.|->)\s*([A-Za-z_]\w*)")


def load(path):
    if path in P.FROZEN:
        raise SystemExit("%s is held by another agent (proto.FROZEN)" % path)
    return I.load(path)


def find_rec(tu, name):
    t = tu.typedefs.get(name)
    if isinstance(t, I.Rec):
        return t
    for kind in ("struct", "union"):
        if (kind, name) in tu.tags:
            return tu.tags[(kind, name)]
    return None


def cmd_members(path, name):
    tu = load(path)
    rec = find_rec(tu, name)
    if rec is None:
        raise SystemExit("%s: no struct type %s" % (path, name))
    lay = I.layout(rec)
    count = {}
    for r, m, f, line, col in tu.refs:
        if r is rec:
            count[m] = count.get(m, 0) + 1
    print("%s %s: 0x%X bytes%s" % (path, name, lay[0], "" if rec.size_used else " (size not relied on)"))
    for off, size, m, t in lay[2]:
        print("  0x%03X %-28s %s" % (off, I.spell(t, m or ""), ("%d use%s" % (count[m], "" if count[m] == 1 else "s")) if m in count else "-"))


def rename_members(path, name, mapping):
    """-> (number renamed, [problems])"""
    tu = load(path)
    rec = find_rec(tu, name)
    if rec is None:
        raise SystemExit("%s: no struct type %s" % (path, name))
    lines = open(os.path.join(ROOT, path)).read().split("\n")
    todo = {}
    in_macros = set()
    for r, m, f, line, col in tu.refs:
        if r is rec and m in mapping and f == path:
            todo.setdefault(line, []).append((col, m))
    n = 0
    problems = []
    todo_lines = {l - 1 for l in todo}      # 0-based indices that have accesses of their own
    for line in sorted(todo):
        text = lines[line - 1]
        refs = sorted(set(todo[line]), reverse=True)
        # The parser's columns are the PREPROCESSED line's: a macro earlier on
        # the line (NULL -> ((void *)0)) shifts them, and a shifted column can
        # land on another access of the same name (`a.unk00->unk00`: the
        # outer one's column pointed at the inner). So an access is placed by
        # its ordinal among the member accesses of the preprocessed line,
        # mapped onto the same ordinal in the source line, when the two lines
        # spell the same sequence of member names.
        pp = getattr(tu, "pp", {}).get((path, line))
        if pp is not None:
            ppm = [(mo.start(1), mo.group(1)) for mo in ACCESS.finditer(P.blank_comments(pp))]
            sm = [(mo.start(1), mo.group(1)) for mo in ACCESS.finditer(P.blank_comments(text))]
            if [x for _, x in ppm] == [x for _, x in sm]:
                where = {s: k for k, (s, _) in enumerate(ppm)}
                pos = []
                for c, m in refs:
                    k = where.get(c - 1)
                    if k is None or ppm[k][1] != m:
                        pos = None
                        break
                    pos.append((sm[k][0], m))
                if pos is not None:
                    for s, m in sorted(pos, reverse=True):
                        text = text[:s] + mapping[m] + text[s + len(m):]
                        n += 1
                    lines[line - 1] = text
                    continue
        # A macro on the line makes the sequences differ (it writes accesses
        # of its own, or copies an argument): place each access by its whole
        # expression as written (inventory.access_sig), which tells chains
        # (`a->unk34->unk34`) apart and finds a macro argument's access in
        # the source text however often the macro repeats it.
        sigs = getattr(tu, "sigs", {})
        blanked = P.blank_comments(text)
        spans = set()
        for c, m in refs:
            s = sigs.get((path, line, c))
            hits = [mo.start(1) for mo in re.finditer(s, blanked)] if s else []
            if not hits:
                spans = None
                break
            spans.update((h, m) for h in hits)
        if spans:
            for s, m in sorted(spans, reverse=True):
                text = text[:s] + mapping[m] + text[s + len(m):]
                n += 1
            lines[line - 1] = text
            continue
        # the sequences differ (a macro on the line writes member accesses
        # of its own): accept only if every access to a member of that
        # name on the line is ours
        ok = True
        for m in sorted({m for c, m in refs}):
            want = sum(1 for c, mm in refs if mm == m)
            have = len(re.findall(r"(?:\.|->)\s*%s\b" % re.escape(m), P.blank_comments(text)))
            if have == 0:
                # the access is written in a macro's body, not on this line
                in_macros.add(m)
                continue
            if want < have:
                # another struct's member of the same name is on the line too
                ok = False
                problems.append("%s:%d: %d access(es) to .%s of %s among %d on the line: %s" % (path, line, want, m, name, have, text.strip()))
            # want > have: a macro on the line repeats its argument (MAX, MIN),
            # so every written access is ours
            if want > have:
                # ... and when the macro call runs over several lines, cpp
                # reports all of it on the first: follow it to its close
                depth = P.blank_comments(text).count("(") - P.blank_comments(text).count(")")
                k = line
                while depth > 0 and k < len(lines) and k not in todo_lines:
                    cl = P.blank_comments(lines[k])
                    lines[k], c = re.subn(r"((?:\.|->)\s*)%s\b" % re.escape(m), lambda mo: mo.group(1) + mapping[m], lines[k])
                    n += c
                    depth += cl.count("(") - cl.count(")")
                    k += 1
        refs = [(c, m) for c, m in refs if m not in in_macros]
        if ok:
            for m in sorted({m for c, m in refs}):
                text, k = re.subn(r"((?:\.|->)\s*)%s\b" % re.escape(m), lambda mo: mo.group(1) + mapping[m], text)
                n += k
        lines[line - 1] = text
    # accesses written inside #define bodies: rename there, and say so, because
    # a macro's text is not typed and this is by name only
    if in_macros:
        i = 0
        while i < len(lines):
            if re.match(r"^\s*#\s*define\b", lines[i]):
                j = i
                while lines[j].rstrip().endswith("\\") and j + 1 < len(lines):
                    j += 1
                for k in range(i, j + 1):
                    for m in sorted(in_macros):
                        lines[k], c = re.subn(r"((?:\.|->)\s*)%s\b" % re.escape(m), lambda mo: mo.group(1) + mapping[m], lines[k])
                        if c:
                            n += c
                            print("    in a macro body, by name: line %d, .%s -> .%s (%d)" % (k + 1, m, mapping[m], c))
                i = j
            i += 1
    open(os.path.join(ROOT, path), "w").write("\n".join(lines))
    return n, problems


def leftovers(path, rows):
    """After a rename: (stale, untyped) for rows = {type: {old: new}}.
    stale: accesses the parser places on the type that still spell an old name;
    untyped: accesses spelling an old name whose left side the parser could not
    type (so nothing could decide whether they are the type's). Each is
    (line, text). Raises whatever the parse raises."""
    tu = load(path)
    stale, untyped = [], []
    lines = open(os.path.join(ROOT, path)).read().split("\n")
    recs = {}
    for typ in rows:
        r = find_rec(tu, typ)
        if r is not None:
            recs[id(r)] = typ
    for r, m, f, line, col in tu.refs:
        typ = recs.get(id(r))
        if typ is not None and f == path and m in rows[typ]:
            stale.append((line, "%s.%s" % (typ, m), lines[line - 1].strip()))
    olds = {m for mp in rows.values() for m in mp}
    for m, f, line, col in tu.unresolved:
        if f == path and m in olds:
            untyped.append((line, m, lines[line - 1].strip()))
    return stale, untyped


def definition_span(path, name):
    """Lines of `typedef struct [Tag] { ... } Name;`, or of a header's
    `struct Tag { ... };`, (0-based, inclusive), or None."""
    raw = open(os.path.join(ROOT, path)).read()
    clean = P.blank_comments(raw).split("\n")
    i = 0
    while i < len(clean):
        if re.match(r"^\s*typedef\s+(struct|union)\b[^;{]*\{?\s*$", clean[i]) or re.match(r"^\s*typedef\s+(struct|union)\b[^;]*\{", clean[i]):
            depth = 0
            j = i
            seen = False
            while j < len(clean):
                depth += clean[j].count("{")
                seen = seen or "{" in clean[j]
                depth -= clean[j].count("}")
                if seen and depth == 0:
                    break
                j += 1
            tail = clean[j][clean[j].rindex("}") + 1:] if "}" in clean[j] else ""
            k = j
            while ";" not in tail and k + 1 < len(clean):
                k += 1
                tail += clean[k]
            names = [x.strip(" *") for x in tail.split(";")[0].split(",")]
            if name in names:
                if len(names) != 1:
                    raise SystemExit("%s: %s shares its definition with %s" % (path, name, names))
                return i, k
            i = k
        i += 1
    # a module header's form: `struct Tag { ... };` (the typedef is in
    # include/types.h; Tag is the name, or the tag types.h gives it)
    tag = name
    tm = re.search(r"^typedef\s+(?:struct|union)\s+(\w+)\s+%s\s*;" % re.escape(name),
                   open(os.path.join(ROOT, "include", "types.h")).read(), re.M)
    if tm:
        tag = tm.group(1)
    for i in range(len(clean)):
        if re.match(r"^\s*(struct|union)\s+%s\s*\{?\s*$" % re.escape(tag), clean[i]) or \
                re.match(r"^\s*(struct|union)\s+%s\s*\{" % re.escape(tag), clean[i]):
            depth, seen = 0, False
            for j in range(i, len(clean)):
                depth += clean[j].count("{") - clean[j].count("}")
                seen = seen or "{" in clean[j]
                if seen and depth == 0:
                    return i, j
    return None


def drop_def(path, name):
    span = definition_span(path, name)
    if span is None:
        return None
    lines = open(os.path.join(ROOT, path)).read().split("\n")
    a, b = span
    # A comment block directly above is NOT deleted: it is as often a section
    # heading for everything that follows as a note on this one type. It is
    # reported, so that one which did describe the type can be moved by hand.
    c = a
    above = []
    if a > 0 and lines[a - 1].rstrip().endswith("*/"):
        k = a - 1
        while k >= 0 and "/*" not in lines[k]:
            k -= 1
        if k >= 0 and lines[k].lstrip().startswith("/*"):
            above = lines[k:a]
    removed = lines[c:b + 1]
    del lines[c:b + 1]
    # do not leave two blank lines where there was one
    if 0 < c < len(lines) and not lines[c].strip() and not lines[c - 1].strip():
        del lines[c]
    open(os.path.join(ROOT, path), "w").write("\n".join(lines))
    return ["(comment left in place above the deleted definition:)"] + above + ["(deleted:)"] + removed if above else removed


def rename_type(path, old, new):
    if old == new:
        return 0
    raw = open(os.path.join(ROOT, path)).read()
    # not inside a string literal: `Platform` -> `Plat` once turned the
    # allocation name "Platform" and three warnings into other strings
    # (objcheck caught it by the .rodata size)
    pat = re.compile(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % re.escape(old))
    out, n, last = [], 0, 0
    for m in re.finditer(r'"(?:[^"\\\n]|\\.)*"', raw):
        seg, k = pat.subn(new, raw[last:m.start()])
        out += [seg, m.group(0)]
        n += k
        last = m.end()
    seg, k = pat.subn(new, raw[last:])
    out.append(seg)
    n += k
    open(os.path.join(ROOT, path), "w").write("".join(out))
    return n


def cmd_adopt(path, local, shared, mapping, keep_def, quiet=False):
    n, problems = (0, [])
    if mapping:
        n, problems = rename_members(path, local, mapping)
    removed = None
    if not keep_def:
        removed = drop_def(path, local)
        if removed is None:
            problems.append("%s: no definition of %s found to delete" % (path, local))
    k = rename_type(path, local, shared)
    print("%s: %s -> %s, %d member access(es) renamed, %d mention(s) of the type renamed%s" % (
        path, local, shared, n, k, "" if keep_def else ", definition deleted"))
    if removed and not quiet:
        for l in removed:
            print("    | " + l)
    for p in problems:
        print("  PROBLEM " + p)
    return 1 if problems else 0


def main():
    a = sys.argv[1:]
    if len(a) < 3:
        sys.exit(__doc__)
    cmd, path = a[0], a[1]
    if cmd == "members":
        cmd_members(path, a[2])
    elif cmd == "drop":
        r = drop_def(path, a[2])
        print("\n".join(r) if r else "no definition of %s in %s" % (a[2], path))
    elif cmd == "adopt":
        local = a[2]
        shared, mapping, keep = local, {}, False
        quiet = False
        i = 3
        while i < len(a):
            if a[i] == "--as":
                shared = a[i + 1]
                i += 2
            elif a[i] == "--map":
                mapping = dict(x.split("=") for x in a[i + 1].split(",") if x)
                i += 2
            elif a[i] == "--keep-def":
                keep = True
                i += 1
            elif a[i] == "--quiet":
                quiet = True
                i += 1
            else:
                sys.exit("unknown option " + a[i])
        sys.exit(cmd_adopt(path, local, shared, mapping, keep, quiet))
    else:
        sys.exit(__doc__)




# --------------------------------------------------------------------------
# adoption by offset: the file's own layout is mapped onto the shared one

def shared_rec(tu, name):
    for r in tu.recs:
        if r.origin.startswith("include/") and (name in r.names or r.tag == name) and r.fields is not None:
            return r
    return None


def local_rec(tu, name):
    for r in reversed(tu.recs):
        if not r.origin.startswith("include/") and (name in r.names or r.tag == name) and r.fields is not None:
            return r
    return None


def shared_decl_in_scope(tu, name):
    return any(d.name == name and d.origin.startswith("include/") for d in tu.decls)


# FIT_BIAS=0x38: the local struct is a view of the shared one that starts that
# many bytes in (levplat.c's `Aud` at 0x8028FA00 against `Camera` at
# 0x8028F9C8). The global's name and its extern are changed by hand.
BIAS = int(os.environ.get("FIT_BIAS", "0"), 0)

INTS = {"s8": 1, "u8": 1, "char": 1, "s16": 2, "u16": 2, "s32": 4, "u32": 4}


def compatible(a, b):
    """Shapes of a local member and a shared one. -> None if they can stand for
    each other, else why not; "sign" when only signedness differs."""
    sa, sb = I.shape(a), I.shape(b)
    if sa == sb:
        return None
    if isinstance(sa, str) and isinstance(sb, str) and sa in INTS and sb in INTS and INTS[sa] == INTS[sb]:
        return "sign"
    if isinstance(sa, str) and isinstance(sb, str) and {sa, sb} <= {"ptr", "s32", "u32"}:
        return "sign"           # a pointer the file kept in an integer: the compiler will say
    return "local %s, shared %s" % (I.spell(a), I.spell(b))


def path_at(rec, off, t, notes):
    """The member path of `rec` that is the local member of type t at `off`."""
    lay = I.layout(rec)
    want = I.size_align(t)[0]
    for o, s, name, ft in lay[2]:
        if o == off:
            why = compatible(t, ft)
            if why is None or why == "sign":
                if why:
                    notes.append("sign")
                return name
        if o <= off < o + s:
            inner = ft
            prefix = name
            rel = off - o
            while True:
                if isinstance(inner, I.Arr):
                    es = I.size_align(inner.of)[0]
                    i = rel // es
                    prefix += "[%d]" % i
                    rel -= i * es
                    inner = inner.of
                    if rel == 0:
                        why = compatible(t, inner)
                        if why is None or why == "sign":
                            return prefix
                        if not isinstance(inner, (I.Rec, I.Arr)):
                            return None
                    continue
                if isinstance(inner, I.Rec):
                    sub = path_at(inner, rel, t, notes)
                    return prefix + "." + sub if sub else None
                return None
    return None


def cmd_adopt_offset(path, local, shared, dry=False):
    tu = load(path)
    S = shared_rec(tu, shared)
    L = local_rec(tu, local)
    if S is None:
        raise SystemExit("%s: no module header (include/) defines %s" % (path, shared))
    if L is None:
        raise SystemExit("%s: no local definition of %s" % (path, local))
    ll = I.layout(L)
    sl = I.layout(S)
    mapping, problems, signs = {}, [], []
    for off, size, name, t in ll[2]:
        if name not in L.used:
            continue
        notes = []
        p = path_at(S, off + BIAS, t, notes)
        if p is None:
            problems.append("+0x%X %s: no member of %s there with that shape" % (off + BIAS, I.spell(t, name), shared))
        else:
            if p != name:
                mapping[name] = p
            if notes:
                signs.append("+0x%X %s is %s in %s" % (off, I.spell(t, name), p, shared))
    if L.size_used and ll[0] != sl[0] and not BIAS:
        signs.append("size 0x%X here, 0x%X shared (the file declares objects of it or does arithmetic on it)" % (ll[0], sl[0]))
    # the sub-objects: a pointer in the shared struct to a tag the header leaves
    # incomplete is completed by this file's own type for that offset
    retag = {}
    for off, size, name, t in sl[2]:
        if isinstance(t, I.Ptr) and isinstance(t.to, I.Rec) and t.to.fields is None and t.to.tag:
            for lo, ls, lname, lt in ll[2]:
                if lo == off and isinstance(lt, I.Ptr) and isinstance(lt.to, I.Rec) and lt.to.fields is not None \
                        and not lt.to.origin.startswith("include/") and lt.to is not L:
                    if lt.to.tag != t.to.tag:
                        retag[lt.to.name] = (lt.to.tag, t.to.tag)
    print("%s: %s -> %s" % (path, local, shared))
    for k, v in sorted(mapping.items()):
        print("    .%s -> .%s" % (k, v))
    for k, (old, new) in retag.items():
        print("    struct tag of %s: %s -> %s" % (k, old or "(none)", new))
    for s in signs:
        print("    NOTE " + s)
    for p in problems:
        print("    PROBLEM " + p)
    if problems or dry:
        return 1 if problems else 0
    n, probs = rename_members(path, local, mapping) if mapping else (0, [])
    for p in probs:
        print("    PROBLEM " + p)
    for k, (old, new) in retag.items():
        set_tag(path, k, old, new)
    removed = drop_def(path, local)
    k = rename_type(path, local, shared)
    print("    %d member access(es) renamed, %d mention(s) of the type renamed" % (n, k))
    return 1 if probs else 0


def set_tag(path, name, old, new):
    span = definition_span(path, name)
    if span is None:
        raise SystemExit("%s: cannot find the definition of %s to tag it" % (path, name))
    lines = open(os.path.join(ROOT, path)).read().split("\n")
    a = span[0]
    lines[a], n = re.subn(r"^(\s*typedef\s+struct)(\s+\w+)?(\s*\{)", r"\1 %s\3" % new, lines[a])
    if n != 1:
        raise SystemExit("%s:%d: cannot tag `%s`" % (path, a + 1, lines[a]))
    text = "\n".join(lines)
    if old:
        text = re.sub(r"\bstruct\s+%s\b" % re.escape(old), "struct " + new, text)
    open(os.path.join(ROOT, path), "w").write(text)


if __name__ == "__main__":
    if len(sys.argv) > 1 and sys.argv[1] in ("fit", "fit-dry"):
        sys.exit(cmd_adopt_offset(sys.argv[2], sys.argv[3], sys.argv[4], sys.argv[1] == "fit-dry"))
    main()
