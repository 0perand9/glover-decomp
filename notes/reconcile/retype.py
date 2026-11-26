#!/usr/bin/env python3
"""
Bring one file's use of a type into line with the shared definition in
include/structs.h. Edits the file only; `make objcheck` is the judge.

    retype.py members FILE Type
        the members of FILE's own Type that its code reaches, with counts
    retype.py adopt FILE Local [--as Shared] [--map old=new,old=new] [--keep-def]
        rename the members the shared definition spells differently (type-aware:
        only accesses whose left side has that struct type), rename the type
        Local -> Shared everywhere in the file, and delete FILE's own definition
        of it (printed, so that a comment worth keeping can go to the header)
    retype.py drop FILE Name
        delete FILE's definition of Name only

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


def load(path):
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
    for r, m, f, line, col in tu.refs:
        if r is rec and m in mapping and f == path:
            todo.setdefault(line, []).append((col, m))
    n = 0
    problems = []
    for line in sorted(todo):
        text = lines[line - 1]
        refs = sorted(set(todo[line]), reverse=True)
        placed = all(text[c - 1:c - 1 + len(m)] == m and not re.match(r"\w", text[c - 1 + len(m):c + len(m)] or " ")
                     and re.search(r"(\.|->)\s*$", text[:c - 1]) for c, m in refs)
        if placed:
            for c, m in refs:
                text = text[:c - 1] + mapping[m] + text[c - 1 + len(m):]
                n += 1
        else:
            # columns are off (a comment or a macro earlier on the line): accept
            # only if every access to a member of that name on the line is ours
            ok = True
            for m in sorted({m for c, m in refs}):
                want = sum(1 for c, mm in refs if mm == m)
                have = len(re.findall(r"(?:\.|->)\s*%s\b" % re.escape(m), P.blank_comments(text)))
                if want != have:
                    ok = False
                    problems.append("%s:%d: %d access(es) to .%s of %s among %d on the line: %s" % (path, line, want, m, name, have, text.strip()))
            if ok:
                for m in sorted({m for c, m in refs}):
                    text, k = re.subn(r"((?:\.|->)\s*)%s\b" % re.escape(m), lambda mo: mo.group(1) + mapping[m], text)
                    n += k
        lines[line - 1] = text
    open(os.path.join(ROOT, path), "w").write("\n".join(lines))
    return n, problems


def definition_span(path, name):
    """Lines of `typedef struct [Tag] { ... } Name;` (0-based, inclusive), or None."""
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
    out, n = re.subn(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % re.escape(old), new, raw)
    open(os.path.join(ROOT, path), "w").write(out)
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


if __name__ == "__main__":
    main()
