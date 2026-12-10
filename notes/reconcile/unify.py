#!/usr/bin/env python3
"""
One definition per struct: the driver.

Every game file named its structs for itself, so the same record is defined in
several files. For each typedef name that two or more game files define, this
finds a definition that SERVES every file (each member any file's code reaches
has a member of the same shape at the same offset in it), moves that
definition's text to include/structs.h, and has every file adopt it with
`retype.py fit` (member accesses are respelled BY OFFSET, the local definition
is deleted). A definition under another name in another file joins in when it
completes the same struct TAG (`typedef struct ObjPlane {...} Poly;` beside
`typedef struct ObjPlane {...} Plane;`): one tag is one object.

The judge is the build: EVERY game object is recompiled (a name or tag moved to
the header can break a file that never defined the struct) and
`objcheck.py check` must find each linking to the same bytes as the verified
baseline. A candidate that fails anything is reverted and logged; one that
passes is committed by itself.

    unify.py plan               what would be tried, and what is skipped and why
    unify.py run [NAME ...]     do it (all candidates, or the names given)
    unify.py run --merge [NAME ...]
                                also try names no single definition serves, with
                                a definition merged from the members each file
                                reaches (padded; names from the first file that
                                reaches the member)
A name is left alone when
  - a header already defines it, or two definitions of it conflict where both
    files use the bytes (those are different objects under one name, or a real
    disagreement: inventory_structs.md, HARD);
  - the serving definition names a type only its file has (it becomes eligible
    in a later round, once that type is shared).

Same shell as inventory.py (pycparser, cpp), plus make and the compiler.
The log is notes/reconcile/UNIFY_LOG.md.
"""
import collections
import os
import re
import subprocess
import sys
import time

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inventory as I
import proto as P
import retype as R

ROOT = I.ROOT
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (the game's files: tools/refactor/files.tsv)
# The header a merged definition is written to. There is no catch-all header
# any more: name the owner's (tools/refactor/types.tsv), UNIFY_HEADER=include/X.h.
HDR = os.environ.get("UNIFY_HEADER")
LOG = os.path.join(ROOT, "notes", "reconcile", "UNIFY_LOG.md")
PY = sys.executable


def game_files():
    return sorted(GF.game_files())


def sh(cmd, **kw):
    p = subprocess.run(cmd, cwd=ROOT, stdout=subprocess.PIPE, stderr=subprocess.STDOUT, text=True, **kw)
    return p.returncode, p.stdout


# The include directories the game compiles with (notes/LIBRARIES.md): its
# own and the libraries' public ones.
INCLUDE_DIRS = ("include", "lib/libultra/include", "lib/libsn/include", "lib/audiodrv/include")


def _walk_includes():
    for inc in INCLUDE_DIRS:
        for d, _, fs in os.walk(os.path.join(ROOT, inc)):
            yield inc, d, fs


def header_names():
    """Type names any header the game can include defines (textual, comments blanked)."""
    names = set()
    for _, d, fs in _walk_includes():
        for f in fs:
            if f.endswith(".h"):
                txt = P.blank_comments(open(os.path.join(d, f), errors="replace").read())
                names.update(re.findall(r"\}\s*(\w+)\s*;", txt))
                names.update(re.findall(r"^\s*typedef\b[^;{}]*?\b(\w+)\s*(?:\[[^\]]*\])?\s*;", txt, re.M))
    return names


def header_of(name):
    """The header the game can include whose text ends a struct with `} NAME;`, as an #include path."""
    for inc, d, fs in _walk_includes():
        for f in sorted(fs):
            if f.endswith(".h") and re.search(r"\}\s*%s\s*;" % re.escape(name), P.blank_comments(open(os.path.join(d, f), errors="replace").read())):
                return os.path.relpath(os.path.join(d, f), os.path.join(ROOT, inc))
    return None


def ensure_include(path, header):
    p = os.path.join(ROOT, path)
    lines = open(p).read().split("\n")
    if any(re.match(r'\s*#include\s+"%s"' % re.escape(header), l) for l in lines):
        return
    last = max(i for i, l in enumerate(lines) if re.match(r"\s*#include\b", l))
    lines.insert(last + 1, '#include "%s"' % header)
    open(p, "w").write("\n".join(lines))


def local_named(tu):
    return [r for r in tu.recs if r.fields is not None and r.names and not r.origin.startswith("include/")]


def local_tagged(tu):
    return [r for r in tu.recs if r.fields is not None and r.tag and not r.origin.startswith("include/")]


def drop_tag_def(path, tag):
    """Delete `struct TAG { ... };` (no typedef), which retype.py does not."""
    p = os.path.join(ROOT, path)
    src = open(p).read()
    m = re.search(r"^(struct|union)\s+%s\s*\{.*?^\}\s*;[^\n]*\n" % re.escape(tag), src, re.S | re.M)
    if not m:
        return False
    open(p, "w").write(src[:m.start()] + src[m.end():])
    return True


def reached(rec):
    lay = I.layout(rec)
    return [(o, s, n, t) for o, s, n, t in lay[2] if n in rec.used] if lay else None


def serves(base, other):
    """Every member `other`'s file reaches has a counterpart of that shape in base."""
    lb, lo = I.layout(base), I.layout(other)
    if lb is None or lo is None:
        return False
    for off, size, name, t in reached(other):
        try:
            if R.path_at(base, off, t, []) is None:
                return False
        except Exception:
            return False
    return True


def local_deps(rec):
    """Named types only this file has that the definition's text mentions."""
    out, seen = set(), set()

    def walk(t):
        if id(t) in seen:
            return
        seen.add(id(t))
        if isinstance(t, I.Ptr):
            walk(t.to)
        elif isinstance(t, I.Arr):
            walk(t.of)
        elif isinstance(t, I.Fn):
            walk(t.ret)
            for p in t.params:
                walk(p)
        elif isinstance(t, I.Rec):
            if t is rec:
                return
            if t.origin.startswith("include/"):
                return
            if t.names or (t.tag and t.fields is not None):
                out.add(t.name)
                return
            for _, ft in (t.fields or []):
                walk(ft)

    for _, ft in rec.fields:
        walk(ft)
    return out


def conflict_hard(a, b):
    return I.compare_recs(a, b)[0] == "HARD"


def analyse(tus, merge=False):
    """-> (ready, skipped): ready = [dict(name, base, members=[(path, local)], text?)], skipped = {name: why}"""
    hdr = header_names()
    by_name = collections.defaultdict(list)
    by_tag = collections.defaultdict(list)
    for tu in tus:
        for r in local_named(tu):
            by_name[r.names[0]].append((tu.path, r))
        for r in local_tagged(tu):
            by_tag[r.tag].append((tu.path, r))
    ready, skipped = [], {}
    for name, same in sorted(by_name.items(), key=lambda kv: (-len(kv[1]), kv[0])):
        defs = list(same)
        have = {d[0] for d in defs}
        # other names for the same tag, in files that do not also define `name`
        for tag in {d[1].tag for d in same if d[1].tag}:
            for path, r in by_tag[tag]:
                if path not in have:
                    defs.append((path, r))
                    have.add(path)
        if len(defs) < 2:
            continue
        if name in hdr:
            h = header_of(name)
            if h is None or h == "structs.h":
                skipped[name] = "a header already defines %s" % name
                continue
            # an SDK type the files each wrote out for themselves: adopt the header's
            ready.append(dict(name=name, base=None, text=None, header=h,
                              members=[(d[0], d[1].names[0], False) for d in same]))
            continue
        clash = [tu.path for tu in tus if tu.path not in have and name in tu.typedefs]
        if clash:
            skipped[name] = "%s is another type's name in %s" % (name, ", ".join(R_short(c) for c in clash))
            continue
        order = sorted(same, key=lambda d: (-(I.layout(d[1]) or (0,))[0], -len(reached(d[1]) or []), d[0]))
        # every definition that serves the rest, best first: when one file's
        # accesses cannot be respelled (a member named through a macro
        # argument), its own definition is tried as the text instead
        alts = [cand for cand in order if all(serves(cand[1], o[1]) for o in defs if o is not cand)]
        base = alts[0] if alts else None
        # (file, the file's name for it, True when it is a bare `struct TAG {...};`)
        members = [(d[0], d[1].names[0] if d[1].names else d[1].tag, not d[1].names) for d in defs]
        if base is None:
            hard = any(conflict_hard(a[1], b[1]) for i, a in enumerate(defs) for b in defs[i + 1:])
            if hard:
                skipped[name] = "definitions conflict where both files use the bytes (HARD): %d definitions" % len(defs)
                continue
            if not merge:
                skipped[name] = "no single definition serves all %d files (needs a merged one: --merge)" % len(defs)
                continue
            text, why = merged_text(name, defs)
            if text is None:
                skipped[name] = "merge: " + why
                continue
            deps = set()
            for _, r in defs:
                deps |= {d for d in local_deps(r) if d not in {m[1] for m in members}}
            if deps:
                skipped[name] = "merged definition names types local to the files: %s" % ", ".join(sorted(deps))
                continue
            ready.append(dict(name=name, base=None, members=members, text=text))
            continue
        deps = local_deps(base[1])
        if deps:
            skipped[name] = "its definition (%s) names types only that file has: %s" % (base[0], ", ".join(sorted(deps)))
            continue
        ready.append(dict(name=name, base=base[0], members=members, text=None, alts=[x[0] for x in alts]))
    return ready, skipped


def merged_text(name, defs):
    """A definition built from the members each file reaches; None, why if they collide."""
    at = {}
    size = 0
    for path, r in defs:
        lay = I.layout(r)
        if lay is None:
            return None, "incomplete in %s" % path
        if r.size_used:
            if size and lay[0] != size:
                return None, "two files rely on different sizes (0x%X, 0x%X)" % (size, lay[0])
            size = lay[0]
        for off, s, n, t in reached(r):
            if off in at:
                if repr(I.shape(at[off][2])) != repr(I.shape(t)):
                    return None, "+0x%X is %s in one file and %s in another" % (off, I.spell(at[off][2]), I.spell(t))
                continue
            at[off] = (s, n, t, path)
    out, cur, used = [], 0, set()
    for off in sorted(at):
        s, n, t, path = at[off]
        if off < cur:
            return None, "+0x%X overlaps the member before it" % off
        if off > cur:
            out.append("    /* 0x%02X */ u8 pad%02X[0x%X];" % (cur, cur, off - cur))
        if n in used or re.match(r"^(pad|unk)", n):
            n = "unk%02X" % off
        used.add(n)
        out.append("    /* 0x%02X */ %s; /* %s */" % (off, I.spell(t, n), R_short(path)))
        cur = off + s
    end = max([size] + [I.layout(r)[0] for _, r in defs])
    if cur < end:
        out.append("    /* 0x%02X */ u8 pad%02X[0x%X];" % (cur, cur, end - cur))
    return "\n".join(["typedef struct %s {" % name] + out + ["} %s; /* 0x%X */" % (name, end)]), None


def R_short(path):
    return GF.short(path)


def def_text(path, name):
    span = R.definition_span(path, name)
    if span is None:
        return None
    lines = open(os.path.join(ROOT, path)).read().split("\n")
    return "\n".join(lines[span[0]:span[1] + 1])


def add_to_header(name, text, files, base):
    if not HDR:
        raise SystemExit("unify: say which module header gets %s: UNIFY_HEADER=include/X.h (tools/refactor/types.tsv)" % name)
    p = os.path.join(ROOT, HDR)
    src = open(p).read()
    end = src.rindex("#endif")
    who = ", ".join(R_short(f) for f in files)
    note = ("/* %s: one definition for %d files (%s). %s */" % (
        name, len(files), who,
        ("The text is %s's." % GF.resolve(base)) if base else
        "Merged by notes/reconcile/unify.py from the members each file's code reaches; each member names the first file that does."))
    open(p, "w").write(src[:end] + note + "\n" + text + "\n\n" + src[end:])


def revert(files):
    if os.environ.get("UNIFY_KEEP"):      # debugging: leave the failed attempt in the tree
        return
    sh(["git", "checkout", "--", HDR] + files)
    # the objects on disk are the failed attempt's; the checkout gave the
    # sources new mtimes, so the next `make` rebuilds them


def all_objects():
    return ["build/%s.o" % f for f in game_files()]


def attempt(c, log):
    name, members = c["name"], c["members"]
    files = [m[0] for m in members]
    c["files"] = files
    t0 = time.time()
    if c.get("header"):
        for f in files:
            ensure_include(f, c["header"])
        text = None
    else:
        text = c["text"] or def_text(c["base"], name)
        if text is None:
            return fail(c, log, "cannot find the definition's text in %s" % c["base"])
    # the bare `struct TAG` definitions are completed by the shared one, so it
    # has to carry that tag
    tags = sorted({m[1] for m in members if m[2]})
    if len(tags) > 1:
        return fail(c, log, "its files complete more than one bare tag: %s" % ", ".join(tags))
    if tags and text is not None:
        m = re.match(r"(\s*typedef\s+(?:struct|union))(\s+\w+)?(\s*\{)", text)
        if not m:
            return fail(c, log, "cannot give the definition the tag %s" % tags[0])
        old = (m.group(2) or "").strip()
        text = m.group(1) + " " + tags[0] + m.group(3) + text[m.end():]
        if old and old != tags[0]:
            text = re.sub(r"\b(struct|union)\s+%s\b" % re.escape(old), r"\1 " + tags[0], text)
    if text is not None:
        add_to_header(name, text, files, c["base"])
    for f, local, bare in members:
        # a bare tag keeps its spelling (`struct TAG *`): fit it to the shared
        # definition by that tag, then delete the local body
        rc, out = sh([PY, "notes/reconcile/retype.py", "fit", f, local, local if bare else name])
        if rc == 0 and bare and not drop_tag_def(f, local):
            rc, out = 1, "cannot find `struct %s {...};` to delete" % local
        if rc != 0:
            revert(files)
            tail = [l.strip() for l in out.strip().split("\n") if l.strip()]
            return fail(c, log, "retype fit %s %s: %s" % (f, local, " | ".join(tail[-2:])[-260:]))
    objs = all_objects()
    rc, out = sh(["make", "-k"] + objs)
    if rc != 0:
        # make does not show cc1's diagnostics: run the failing compile again
        bad = sorted(set(re.findall(r"build/(src/\w+\.c)\.o\] Error", out)))
        cmds = [l for l in out.split("\n") if l.startswith("tools/sn272/cc1") and bad and ("build/%s" % bad[0][:-2]) in l]
        err = []
        if cmds:
            _, o2 = sh(["bash", "-c", cmds[-1]])
            err = [l for l in o2.split("\n") if l.strip() and "warning" not in l and "In function" not in l and "At top level" not in l][:2]
        revert(files)
        return fail(c, log, "does not compile (%s): %s" % (", ".join(R_short(x) for x in bad) or "?", " | ".join(e.strip()[-150:] for e in err) or out.strip()[-200:]))
    rc, out = sh([P.PYTHON, "notes/reconcile/objcheck.py", "check"] + objs)
    if rc != 0:
        bad = [l.split()[1] for l in out.split("\n") if l.startswith("DIFFERS")]
        fn = [l.strip() for l in out.split("\n") if "functions whose" in l][:2]
        revert(files)
        return fail(c, log, "objects differ: %s %s" % (", ".join(bad), " | ".join(fn)[:300]))
    other = sorted({("struct " if m[2] else "") + m[1] for m in members if m[1] != name})
    sh(["git", "add", HDR] + files)
    rc, out = sh(["git", "commit", "-q", "-m", "%s: one definition of %s (%d files: %s)\n\n%s%s\nEvery game object links to the same bytes (objcheck)." % (
        ("include/" + c["header"]) if c.get("header") else "structs.h", name, len(files), ", ".join(R_short(f) for f in files),
        ("The files each had their own copy of the type include/%s defines; they include it now." % c["header"]) if c.get("header") else
        ("The text is %s's; the others adopt it by offset (retype.py fit)." % GF.resolve(c["base"])) if c["base"] else
        "No one file's definition served the others; this one is merged from the members each file's code reaches.",
        ("\nIt was also called %s (same struct tag)." % ", ".join(other)) if other else "")])
    if rc != 0:
        revert(files)
        return fail(c, log, "commit failed: " + out.strip()[-200:])
    how = ("include/%s" % c["header"]) if c.get("header") else "base %s" % (R_short(c["base"]) if c["base"] else "merged") + ("; also called %s" % ", ".join(other) if other else "")
    log.append(("OK", name, len(files), how, time.time() - t0))
    print("OK    %-22s %2d files  %.0fs  %s" % (name, len(files), time.time() - t0, how), flush=True)
    return True


def fail(c, log, why):
    log.append(("FAIL", c["name"], len(c["members"]), why, 0))
    print("FAIL  %-22s %2d files  %s" % (c["name"], len(c["members"]), why[:300]), flush=True)
    return False


def write_log(log, skipped, rounds):
    ok = [l for l in log if l[0] == "OK"]
    bad = [l for l in log if l[0] == "FAIL"]
    out = ["# unify.py: one definition per struct", "",
           "Written by `notes/reconcile/unify.py run` (%d rounds). %d names now have one definition in `include/structs.h`"
           " (%d local definitions removed); %d were tried and reverted; %d were not tried." % (
               rounds, len(ok), sum(l[2] for l in ok), len(bad), len(skipped)), "",
           "## Unified", "", "| name | files | how |", "|---|---|---|"]
    out += ["| `%s` | %d | %s |" % (l[1], l[2], l[3]) for l in ok]
    out += ["", "## Tried and reverted (the tree is as it was for these)", "", "| name | files | why |", "|---|---|---|"]
    out += ["| `%s` | %d | %s |" % (l[1], l[2], l[3].replace("|", "/")) for l in bad]
    out += ["", "## Not tried", "", "| name | why |", "|---|---|"]
    out += ["| `%s` | %s |" % (n, w) for n, w in sorted(skipped.items())]
    open(LOG, "w").write("\n".join(out) + "\n")


def main():
    a = sys.argv[1:]
    if not a or a[0] not in ("plan", "run"):
        sys.exit(__doc__)
    merge = "--merge" in a
    only = [x for x in a[1:] if not x.startswith("--")]
    if a[0] == "plan":
        tus = [I.load(f) for f in game_files()]
        ready, skipped = analyse(tus, merge)
        for c in ready:
            print("READY %-22s %2d files  base %s%s" % (c["name"], len(c["members"]), R_short(c["base"]) if c["base"] else "(merged)",
                  "  +" + ",".join(sorted({m[1] for m in c["members"] if m[1] != c["name"]})) if any(m[1] != c["name"] for m in c["members"]) else ""))
        for n, w in sorted(skipped.items()):
            print("SKIP  %-22s %s" % (n, w))
        print("%d ready, %d skipped" % (len(ready), len(skipped)))
        return
    rc, out = sh(["git", "status", "--porcelain", "--untracked-files=no"])
    if out.strip():
        sys.exit("the tree has uncommitted changes; unify.py commits per struct and reverts with git checkout")
    log, tried, rounds, skipped = [], set(), 0, {}
    while True:
        rounds += 1
        tus = [I.load(f) for f in game_files()]
        ready, skipped = analyse(tus, merge)
        ready = [c for c in ready if c["name"] not in tried and (not only or c["name"] in only)]
        print("round %d: %d candidates" % (rounds, len(ready)), flush=True)
        if not ready:
            break
        landed = 0
        for c in ready:
            tried.add(c["name"])
            ok = attempt(c, log)
            for alt in (c.get("alts") or [])[1:4]:
                if ok:
                    break
                ok = attempt(dict(c, base=alt), log)
            if ok:
                landed += 1
        write_log(log, {n: w for n, w in skipped.items() if n not in tried}, rounds)
        if not landed:
            break
    write_log(log, {n: w for n, w in skipped.items() if n not in tried}, rounds)
    print("done: %d unified, %d reverted, %d not tried; %s" % (
        sum(1 for l in log if l[0] == "OK"), sum(1 for l in log if l[0] == "FAIL"), len(skipped), os.path.relpath(LOG, ROOT)))


if __name__ == "__main__":
    main()
