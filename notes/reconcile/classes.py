#!/usr/bin/env python3
"""
Which struct definitions, in which files, describe the same object type.

Every game file named its structs for itself, so one name covers several
unrelated layouts (`Obj`, `Node`) and one object goes by several names
(`Actor`, `Scene`, `Ent`, `World`, `Cam`). This finds the groups from how the
code uses the types, not from their names:

  address   two files declare the same global with them (same pointer depth)
  function  two files pass them as the same parameter of one function, or take
            them as its return value (the definition counts as one of the files)
  member    they are what the same-offset members of two structs already in
            one group point to, or are
  tag       they complete a struct tag that include/structs.h declares and
            leaves incomplete (the actor's sub-objects)

and writes notes/reconcile/inventory_classes.md: one section per group with
every definition in it, its size, how many of its members the file's code
reaches, and the links that put it there. A group is a candidate for ONE
definition in include/structs.h. The links are evidence of intent, not proof
of layout: a group whose members conflict is either a wrong link (a function
handed two kinds of object) or a real disagreement, and inventory_structs.md
style comparison inside the group says which.

    classes.py                 write the report
    classes.py --group NAME    print the group containing a type of that name,
                               with a merged layout drafted from the members
                               each file's code reaches
    classes.py --emit TAG SIZE the C text of one struct merged from every
                               definition that completes `struct TAG`, padded
                               to SIZE, with the files that reach each member

Same shell as inventory.py.
"""
import collections
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inventory as I

ROOT = I.ROOT
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (the game's files: tools/refactor/files.tsv)


def base_rec(t):
    """-> (Rec, depth string) for a type that is a struct behind pointers/arrays."""
    depth = ""
    while True:
        if isinstance(t, I.Ptr):
            depth += "*"
            t = t.to
        elif isinstance(t, I.Arr):
            depth += "*" if not depth or True else ""
            t = t.of
        else:
            break
    if isinstance(t, I.Rec) and t.fields is not None:
        return t, depth
    return None, depth


class Groups:
    def __init__(self):
        self.parent = {}
        self.why = collections.defaultdict(list)

    def find(self, x):
        self.parent.setdefault(x, x)
        while self.parent[x] != x:
            self.parent[x] = self.parent[self.parent[x]]
            x = self.parent[x]
        return x

    def union(self, a, b, why):
        ra, rb = self.find(a), self.find(b)
        self.why[a].append((b, why))
        self.why[b].append((a, why))
        if ra != rb:
            self.parent[ra] = rb
            return True
        return False


def key(tu, rec):
    if rec.origin.startswith("include/"):
        return ("include", rec.name)
    return (tu.path, rec.name)


def build(tus, syms):
    g = Groups()
    recs = {}
    for tu in tus:
        for r in tu.recs:
            if r.fields is not None and (r.names or r.tag):
                recs[key(tu, r)] = r
                g.find(key(tu, r))
    # a tag include/structs.h declares and leaves incomplete: every definition
    # that completes it is that object by construction
    shared_tags = set()
    for hp in glob.glob(os.path.join(ROOT, "include", "*.h")):
        shared_tags |= set(re.findall(r"^(?:typedef )?struct (\w+)\b", open(hp).read(), re.M))
    by_tag = collections.defaultdict(list)
    for k, r in recs.items():
        if r.tag in shared_tags:
            by_tag[r.tag].append(k)
    for tag, items in by_tag.items():
        for k in items[1:]:
            g.union(items[0], k, "struct %s (include/)" % tag)
    # address
    by_addr = collections.defaultdict(list)
    for tu in tus:
        for d in tu.decls:
            if d.kind != "obj":
                continue
            a = I.addr_of(d.name, syms)
            r, depth = base_rec(d.t)
            if a is None or r is None or not (r.names or r.tag):
                continue
            # an array of T and a single T at one address are the same T
            depth = depth.replace("*", "", 1) if isinstance(d.t, I.Arr) else depth
            by_addr[(a, depth)].append((key(tu, r), d.name))
    for (a, depth), items in by_addr.items():
        for (k, name) in items[1:]:
            if k != items[0][0]:
                g.union(items[0][0], k, "address 0x%08X (%s)" % (a, name))
    # function parameters and returns
    by_fn = collections.defaultdict(list)
    for tu in tus:
        seen = set()
        for d in tu.decls:
            if d.kind not in ("fn", "fndef") or not isinstance(d.t, I.Fn):
                continue
            slots = [("return", d.t.ret)] + [("arg%d" % i, p) for i, p in enumerate(d.t.params or [])]
            for slot, t in slots:
                r, depth = base_rec(t)
                if r is None or not (r.names or r.tag):
                    continue
                k = key(tu, r)
                if (d.name, slot, k) in seen:
                    continue
                seen.add((d.name, slot, k))
                by_fn[(d.name, slot, depth)].append(k)
    for (name, slot, depth), items in by_fn.items():
        for k in items[1:]:
            if k != items[0]:
                g.union(items[0], k, "%s of %s" % (slot, name))
    # members at the same offset of structs already grouped, to a fixed point
    tu_of = {}
    for tu in tus:
        for r in tu.recs:
            tu_of[id(r)] = tu
    changed = True
    while changed:
        changed = False
        classes = collections.defaultdict(list)
        for k in recs:
            classes[g.find(k)].append(k)
        for root, ks in classes.items():
            if len(ks) < 2:
                continue
            at = collections.defaultdict(list)
            for k in ks:
                lay = I.layout(recs[k])
                if not lay:
                    continue
                for off, size, name, t in lay[2]:
                    r, depth = base_rec(t)
                    if r is None or not (r.names or r.tag):
                        continue
                    tu = tu_of.get(id(r))
                    if tu is None:
                        continue
                    at[(off, depth)].append((key(tu, r), k, name))
            for (off, depth), items in at.items():
                for (kk, owner, name) in items[1:]:
                    if kk != items[0][0]:
                        if g.union(items[0][0], kk, "member +0x%X of %s" % (off, recs[owner].name if owner in recs else "?")):
                            changed = True
    return g, recs


def used_fields(rec):
    lay = I.layout(rec)
    return [(o, s, n, t) for o, s, n, t in lay[2] if n in rec.used] if lay else []


def draft(members, recs):
    """A merged layout from the members each definition's file reaches."""
    at = collections.defaultdict(list)       # offset -> [(spelling, shape, size, file, name)]
    size = 0
    sized = []
    for k in members:
        r = recs[k]
        lay = I.layout(r)
        if not lay:
            continue
        if r.size_used:
            sized.append((lay[0], k))
        for o, s, n, t in used_fields(r):
            at[o].append((I.spell(t), repr(I.shape(t)), s, k[0], n))
    out = []
    conflicts = []
    cur = 0
    for off in sorted(at):
        items = at[off]
        shapes = collections.defaultdict(list)
        for it in items:
            shapes[it[1]].append(it)
        best = max(shapes.values(), key=lambda v: (len(v), v[0][2]))
        spelling, _, s, _, name = best[0]
        if len(shapes) > 1:
            conflicts.append("+0x%X: %s" % (off, "; ".join("%s (%s)" % (v[0][0], ", ".join(sorted({short(i[3]) for i in v}))) for v in shapes.values())))
        if off < cur:
            conflicts.append("+0x%X: %s overlaps the member before it" % (off, spelling))
            continue
        if off > cur:
            out.append("    /* 0x%02X */ u8 pad%02X[0x%X];" % (cur, cur, off - cur))
        files = ", ".join(sorted({short(i[3]) for i in items}))
        names = sorted({i[4] for i in items})
        out.append("    /* 0x%02X */ %-28s /* %s; named %s */" % (off, spelling + " unk%02X;" % off, files, ", ".join(names)))
        cur = off + s
    return out, conflicts, sized, cur


def emit(members, recs, tag, size):
    """C text of a merged struct for include/structs.h, from the members reached."""
    at = collections.defaultdict(list)
    for k in members:
        r = recs[k]
        for o, s, n, t in used_fields(r):
            at[o].append((t, s, k[0], n))
    width = 3 if size > 0xFF else 2
    fmt = "    /* 0x%%0%dX */ " % width
    out, cur, notes = [], 0, []
    for off in sorted(at):
        items = at[off]
        shapes = collections.defaultdict(list)
        for it in items:
            shapes[repr(I.shape(it[0]))].append(it)
        best = max(shapes.values(), key=lambda v: (len(v), v[0][1]))
        t, s = best[0][0], best[0][1]
        if off < cur:
            notes.append("+0x%X: %s overlaps the member before it (%s)" % (off, I.spell(t), ", ".join(sorted({short(i[2]) for i in items}))))
            continue
        if len(shapes) > 1:
            notes.append("+0x%X: %s" % (off, "; ".join("%s (%s)" % (I.spell(v[0][0]), ", ".join(sorted({short(i[2]) for i in v}))) for v in shapes.values())))
        if off > cur:
            out.append(fmt % cur + "u8 pad%0*X[0x%X];" % (width, cur, off - cur))
        name = "unk%0*X" % (width, off)
        base, depth = base_rec(t)
        if base is not None and not base.origin.startswith("include/"):
            # a type only that file has: the header cannot name it
            spelled = ("void *%s" % name) if isinstance(t, I.Ptr) else ("u8 %s[0x%X]" % (name, s))
            notes.append("+0x%X: %s is local to %s; written %s" % (off, I.spell(t), ", ".join(sorted({short(i[2]) for i in items})), spelled.split(name)[0].strip()))
        else:
            spelled = I.spell(t, name)
        files = ", ".join(sorted({short(i[2]) for i in items}))
        out.append((fmt % off + "%-22s" % (spelled + ";") + " /* %s */" % files))
        cur = off + s
    if size and cur < size:
        out.append(fmt % cur + "u8 pad%0*X[0x%X];" % (width, cur, size - cur))
    end = max(size, cur)
    print("typedef struct %s {" % tag)
    print("\n".join(out))
    print("} %s; /* 0x%X */" % (tag, end))
    for n in notes:
        print("// " + n)


def short(path):
    return GF.short(path)


def main():
    files = sorted(GF.game_files())
    tus = [I.load(f) for f in files]
    syms = I.symbol_table()
    g, recs = build(tus, syms)
    classes = collections.defaultdict(list)
    for k in recs:
        classes[g.find(k)].append(k)
    multi = sorted((ks for ks in classes.values() if len(ks) > 1), key=lambda ks: (-len(ks), sorted(ks)[0]))
    if len(sys.argv) > 3 and sys.argv[1] == "--emit":
        # classes.py --emit TAG SIZE : the definitions that complete `struct TAG`
        tag, size = sys.argv[2], int(sys.argv[3], 0)
        ks = sorted(k for k, r in recs.items() if r.tag == tag and k[0] != "include")
        for k in ks:
            print("// %s %s" % (k[0], k[1]))
        emit(ks, recs, tag, size)
        return
    if len(sys.argv) > 2 and sys.argv[1] == "--group":
        want = sys.argv[2]
        for ks in multi + [ks for ks in classes.values() if len(ks) == 1]:
            if any(k[1] == want for k in ks):
                show(ks, recs, g, True)
        return
    out = ["<!-- generated by notes/reconcile/classes.py; do not edit by hand -->", "# Struct definitions grouped by the object they describe", ""]
    out.append("How the groups are found is in the script's docstring. %d named struct definitions in the game"
               " files fall into %d groups of two or more (%d definitions) and %d that nothing links to another.\n" % (
                   len(recs), len(multi), sum(len(k) for k in multi), sum(1 for ks in classes.values() if len(ks) == 1)))
    for ks in multi:
        out += show(ks, recs, g, False)
    open(os.path.join(ROOT, "notes", "reconcile", "inventory_classes.md"), "w").write("\n".join(out) + "\n")
    print("%d groups of 2+, largest %s" % (len(multi), [len(k) for k in multi[:12]]))


def show(ks, recs, g, verbose):
    ks = sorted(ks)
    names = collections.Counter(k[1] for k in ks)
    title = ", ".join("%s%s" % (n, " x%d" % c if c > 1 else "") for n, c in names.most_common())
    out = ["## %s" % title, ""]
    out.append("| file | type | size | members reached | size relied on | linked by |")
    out.append("|---|---|---|---|---|---|")
    for k in ks:
        r = recs[k]
        lay = I.layout(r)
        why = sorted({w for other, w in g.why.get(k, [])})
        out.append("| %s | `%s` | %s | %d | %s | %s |" % (
            k[0].replace("src/", ""), k[1], "0x%X" % lay[0] if lay else "?", len([n for n in r.used if n]),
            "yes" if r.size_used else "", "; ".join(why[:6]) + (" ..." if len(why) > 6 else "")))
    out.append("")
    d, conflicts, sized, end = draft(ks, recs)
    if conflicts:
        out.append("Conflicts among the members the files reach:")
        out += ["- " + c for c in conflicts]
        out.append("")
    if sized:
        szs = collections.defaultdict(list)
        for s, k in sized:
            szs[s].append(short(k[0]))
        out.append("Sizes relied on: " + "; ".join("0x%X (%s)" % (s, ", ".join(v)) for s, v in sorted(szs.items())))
        out.append("")
    if verbose:
        print("\n".join(out))
        print("typedef struct {")
        print("\n".join(d))
        print("} ?; /* reached up to 0x%X */" % end)
        return []
    return out


if __name__ == "__main__":
    main()
