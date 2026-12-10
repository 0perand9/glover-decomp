#!/usr/bin/env python3
"""
The blocker list: addresses a file still declares as a symbol of its own while
another declaration makes them part of a larger object.

    blockers.py            write notes/reconcile/BLOCKERS.md

Why it matters: under this compiler a member of an object and a global of its
own compile differently as soon as a function touches the object twice (the
member's address is formed off a shared register, its load does not move
across a store into the same object, a hoisted address is shared). A function
written against the free-standing spelling can therefore be a few
instructions away from the ROM for no other reason. code_8019A990.c closed
five long-standing near-misses on exactly this and nothing else.

For every such address the list gives the file, the declaration, the object it
lies in and the member there (by offset, where the shared struct names one),
and every function of that file that uses the symbol, marked:

    UNMATCHED a function that is still a GLOBAL_ASM pragma (in any file)
              references that address in its assembly; the ones with a file
              under notes/nearmiss/ are marked near-miss
    C         only matched C uses it

Entries with an unmatched user come first: those are the ones that may be
costing a match now. A second table turns it round for whoever takes a
function: per unmatched function, every address it references that lies
inside a shared object, with the member it is. Extents are the declared ones (shared
headers first, then any file's own), so an object some file declares too
large shows up as a false entry; each row is a question for the ROM, and
notes/reconcile/member.py is how to ask it.

Same shell as inventory.py.
"""
import collections
import glob
import os
import re
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inventory as I
import proto as P
import retype as R

ROOT = I.ROOT
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (the game's files: tools/refactor/files.tsv)


def functions_using(path, sym):
    """-> ([C functions that use sym], used at file scope only?)"""
    src = open(os.path.join(ROOT, path)).read()
    clean = P.blank_comments(src).split("\n")
    cur = None
    depth = 0
    hits = collections.OrderedDict()
    pat = re.compile(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % re.escape(sym))
    for l in clean:
        if depth == 0:
            m = re.match(r"^(?:[A-Za-z_]\w*[\s\*]+)+(\w+)\s*\([^;]*$", l)
            if m and not l.lstrip().startswith(("extern", "typedef")):
                cur = m.group(1)
        if depth > 0 and cur and pat.search(l):
            hits[cur] = hits.get(cur, 0) + 1
        depth += l.count("{") - l.count("}")
    return hits


def main():
    files = P.game_files()
    tus = {f: I.load(f) for f in files}
    syms = I.symbol_table()
    # every declared object with a known extent: shared headers win
    objs = {}
    for f, tu in tus.items():
        for d in tu.decls:
            if d.kind != "obj":
                continue
            a = I.addr_of(d.name, syms)
            sa = I.size_align(d.t)
            if a is None or not sa or sa[0] <= 4:
                continue
            shared = d.origin.startswith("include/")
            cur = objs.get(a)
            if cur is None or (shared and not cur[3]) or (shared == cur[3] and sa[0] > cur[1]):
                objs[a] = (d.name, sa[0], d.t, shared, f)
    spans = sorted((a, a + v[1], v) for a, v in objs.items())
    nearmiss = {}
    for p in glob.glob(os.path.join(ROOT, "notes", "nearmiss", "*")):
        m = re.search(r"(func_[0-9A-F]{8})", os.path.basename(p))
        if m:
            try:
                nearmiss.setdefault(m.group(1), []).append((os.path.basename(p), open(p, errors="replace").read()))
            except IsADirectoryError:
                pass
    # what every still-unmatched function references, read from its assembly
    asm_refs = collections.defaultdict(set)        # symbol -> {function}
    fn_refs = collections.defaultdict(set)         # function -> {symbol}
    fn_file = {}
    for f, tu in tus.items():
        for p in tu.pragmas:
            fn = os.path.basename(p)[:-2]
            if not fn.startswith("func_"):
                continue
            fn_file[fn] = f
            try:
                txt = open(os.path.join(ROOT, p)).read()
            except OSError:
                continue
            for m in re.finditer(r"%(?:hi|lo)\((D_[0-9A-F]{8})(?:\s*\+\s*(0x[0-9A-Fa-f]+|\d+))?\)", txt):
                a = int(m.group(1)[2:], 16) + (int(m.group(2), 0) if m.group(2) else 0)
                asm_refs["D_%08X" % a].add(fn)
                fn_refs[fn].add(a)
    rows = []
    for f, tu in tus.items():
        pragmas = {os.path.basename(p)[:-2] for p in tu.pragmas if os.path.basename(p).startswith("func_")}
        seen = set()
        for d in tu.decls:
            if d.kind != "obj" or d.origin.startswith("include/") or d.name in seen:
                continue
            a = I.addr_of(d.name, syms)
            if a is None:
                continue
            best = None
            for lo, hi, v in spans:
                if lo < a < hi and v[0] != d.name:
                    if best is None or (v[3] and not best[2][3]) or (v[3] == best[2][3] and hi - lo < best[1] - best[0]):
                        best = (lo, hi, v)
            if best is None:
                continue
            seen.add(d.name)
            lo, hi, (cname, csize, ctype, shared, cfile) = best
            base = ctype
            idx = ""
            if isinstance(base, I.Arr):
                es = I.size_align(base.of)[0]
                idx = "[%d]" % ((a - lo) // es)
                rel = (a - lo) % es
                base = base.of
            else:
                rel = a - lo
            member = None
            if isinstance(base, I.Rec):
                t = d.t.of if isinstance(d.t, I.Arr) else d.t
                member = R.path_at(base, rel, t, [])
                where = "%s%s%s" % (cname, idx, ("." + member) if member else " +0x%X (no member of that type there)" % rel)
            else:
                where = "%s%s%s" % (cname, idx, "" if rel == 0 else " +%d" % rel)
            uses = functions_using(f, d.name)
            un = sorted(asm_refs.get("D_%08X" % a, ()))
            nm = ["%s (%s%s)" % (fn, GF.short(fn_file[fn]), ", near-miss" if fn in nearmiss else "") for fn in un]
            state = "near-miss" if un else "C"
            rows.append(dict(file=f, sym=d.name, decl=I.spell(d.t, d.name), where=where, shared=shared, cfile=cfile,
                             uses=uses, nm=nm, pragmas=len(pragmas), state=state, held=f in P.FROZEN))
    order = {"near-miss": 0, "asm": 1, "C": 2}
    rows.sort(key=lambda r: (order[r["state"]], r["file"], r["sym"]))
    out = ["<!-- generated by notes/reconcile/blockers.py; do not edit by hand -->", "# Blockers: members still declared as globals of their own", ""]
    out.append("What this is and how to read it: the docstring of `blockers.py`. %d symbols in %d files." % (
        len(rows), len({r["file"] for r in rows})))
    out.append("")
    counts = collections.Counter(r["state"] for r in rows)
    out.append("| used by | symbols |\n|---|---|")
    out.append("| a function that is not matched yet references the address | %d |" % counts["near-miss"])
    out.append("| matched C only | %d |" % counts["C"])
    out.append("")
    n_held = len([r for r in rows if r["held"]])
    if P.FROZEN:
        out.append("**%d of the %d wait on a held file** (`proto.FROZEN`: %s). Their rows say WAITS in the first"
                   " column; nobody but that file's agent may respell them until the owner declares the file free."
                   " The other %d can be converted now with `member.py`." % (
                       n_held, len(rows), ", ".join(sorted(f.replace("src/", "") for f in P.FROZEN)), len(rows) - n_held))
    else:
        out.append("No file is held: every row can be converted now (`member.py SYMBOL OBJECT member`, one file at a"
                   " time, `make objcheck` the judge). In the first table the last column names every function still"
                   " in assembly whose code references the address, with the file it is in: whoever writes that"
                   " function needs the member spelling.")
    out.append("")
    titles = {"near-miss": "An unmatched function references the address: the member spelling may be what it needs",
              "asm": "",
              "C": "Used by matched C only (byte-identical today; convert with member.py)"}
    for st in ("near-miss", "asm", "C"):
        part = [r for r in rows if r["state"] == st]
        if not part:
            continue
        out += ["## " + titles[st], "", "| file | declared | is | object declared in | functions that use it |", "|---|---|---|---|---|"]
        for r in part:
            fns = ", ".join("%s%s" % (k, " x%d" % v if v > 1 else "") for k, v in list(r["uses"].items())[:6])
            if len(r["uses"]) > 6:
                fns += ", ... (%d functions)" % len(r["uses"])
            if r["nm"]:
                fns = "UNMATCHED: " + ", ".join(r["nm"]) + ("; matched: " + fns if fns else "")
            out.append("| %s%s | `%s` | `%s` | %s | %s |" % (
                r["file"].replace("src/", ""), " (held: WAITS)" if r["held"] else "", r["decl"], r["where"],
                "structs.h / variables.h" if r["shared"] else r["cfile"].replace("src/", ""), fns or "-"))
        out.append("")
    # names kept linkable only by a line in hardcoded_syms.txt that derives them
    # from the object that contains them (D_X = D_OBJECT + offset;)
    pins = []
    for ln in open(os.path.join(ROOT, "linker_scripts", "hardcoded_syms.txt")):
        m = re.match(r"^\s*(D_[0-9A-F]{8})\s*=\s*(D_[0-9A-F]{8})\s*\+\s*(0x[0-9A-Fa-f]+|\d+)\s*;", ln)
        if m:
            pins.append((m.group(1), m.group(2), int(m.group(3), 0)))
    if pins:
        decl_in = collections.defaultdict(list)
        for f, tu in tus.items():
            for d in tu.decls:
                if d.kind == "obj" and not d.origin.startswith("include/"):
                    if f not in decl_in[d.name]:
                        decl_in[d.name].append(f)
        out += ["## Names that link only through a line in `linker_scripts/hardcoded_syms.txt`", "",
                "Each line there is `NAME = OBJECT + offset;`: OBJECT is defined in C now, and NAME is a member of it",
                "that some file still declares as a global of its own. The line is a debt: it goes when the file",
                "spells the member (`member.py NAME 'OBJECT[i]' member`). Listed with the member each one is.", "",
                "| name | is | declared as a global of its own in | unmatched functions that reference it |", "|---|---|---|---|"]
        for name, obj, off in pins:
            a = int(obj[2:], 16)
            v = objs.get(a)
            where = "%s + 0x%X" % (obj, off)
            if v is not None:
                base, idx, rel = v[2], "", off
                if isinstance(base, I.Arr):
                    es = I.size_align(base.of)[0]
                    idx, rel, base = "[%d]" % (off // es), off % es, base.of
                if isinstance(base, I.Rec):
                    path, mt, rem = I.member_at(base, rel)
                    where = "%s%s%s%s" % (obj, idx, path, (" +%d (inside it)" % rem) if rem else "")
            files = ", ".join("%s%s" % (f.replace("src/", ""), " (held)" if f in P.FROZEN else "") for f in decl_in.get(name, [])) or "(no file declares it)"
            un = ", ".join(sorted(asm_refs.get(name, ()))[:6])
            out.append("| `%s` | `%s` | %s | %s |" % (name, where, files, un or "-"))
        out.append("")
    # the other way round: per unmatched function, the members it will need
    shared_spans = [(lo, hi, v) for lo, hi, v in spans if v[3]]
    out += ["## Per unmatched function: the addresses it references that are members of a shared object", "",
            "Read from the function's assembly (`%hi`/`%lo` operands). When the function is written in C these",
            "are the spellings to use; a global of its own at one of these addresses is the thing to avoid.", "",
            "| function | file | near-miss on record | members |", "|---|---|---|---|"]
    n_fn = 0
    for fn in sorted(fn_refs):
        mem = []
        for a in sorted(fn_refs[fn]):
            for lo, hi, (cname, csize, ctype, shared, cfile) in shared_spans:
                if lo <= a < hi:
                    base, idx, rel = ctype, "", a - lo
                    if isinstance(base, I.Arr):
                        es = I.size_align(base.of)[0]
                        idx, rel, base = "[%d]" % ((a - lo) // es), (a - lo) % es, base.of
                    if isinstance(base, I.Rec):
                        path, mt, _ = I.member_at(base, rel)
                        if rel == 0 and not idx:
                            mem.append("`%s`" % cname)
                        else:
                            mem.append("`D_%08X` = `%s%s%s`" % (a, cname, idx, path))
                    elif idx and (a - lo) >= 0:
                        mem.append("`D_%08X` = `%s%s`" % (a, cname, idx))
                    break
        if mem:
            n_fn += 1
            out.append("| %s | %s | %s | %s |" % (fn, fn_file[fn].replace("src/", ""), "yes" if fn in nearmiss else "",
                                             ", ".join(mem[:14]) + (" ... (%d)" % len(mem) if len(mem) > 14 else "")))
    out.append("")
    out.insert(4, "%d unmatched functions reference a member of a shared object (second table)." % n_fn)
    open(os.path.join(ROOT, "notes", "reconcile", "BLOCKERS.md"), "w").write("\n".join(out) + "\n")
    print("%d symbols: %s" % (len(rows), dict(counts)))


if __name__ == "__main__":
    main()
