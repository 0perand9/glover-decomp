#!/usr/bin/env python3
"""
Apply a table of renames across the tree, byte-neutrally.

    rename.py check TABLE.tsv...     validate the tables, change nothing
    rename.py apply TABLE.tsv...     apply every row not applied yet
    rename.py apply --merge T.tsv    the same after a merge, where a row may be
                                     half applied (old and new name both present)
    rename.py status TABLE.tsv...    applied / pending / conflicting, per row

The tables live in notes/names/*.tsv so that a rename can be re-applied
mechanically after a merge: rows already applied are skipped, rows whose old
name is present again (a merged branch that still spells it) are applied
again. Format, one row per line, tab-separated, `#` starts a comment line:

    kind    old             new             scope           evidence
    func    func_8013FCDC   jalloc          -               "Jalloc" in its own messages; allocates ...
    var     D_8025D690      gJalloc         -               ...
    static  func_80139D70   dbgPrint        src/code_X.c    (file-scope function or variable)
    type    GameCtx         Sched           -               ...
    member  unk668          clientList      Sched           (scope: the struct type's name)

What each kind touches:

- func, var: every whole-word occurrence in src/ (C, headers, assembly) and
  include/, and the name in linker_scripts/symbol_addrs.txt and
  hardcoded_syms.txt. If the old name is address-shaped (func_XXXXXXXX,
  D_XXXXXXXX) and the generated asm/ still refers to it while
  symbol_addrs.txt has no line for it, a line `new = 0xXXXXXXXX;` is added at
  the end of symbol_addrs.txt (unless a line for the new name is there
  already), so that the next split writes the new name
  into the assembly and the link still resolves. A change to symbol_addrs.txt
  means the batch must be verified from a clean split.
- static: the same, inside the one file named as the scope.
- type: whole-word occurrences in src/ and include/ (typedef names and tags).
- member: type-aware, through notes/reconcile/retype.py: only `.old` / `->old`
  whose left side has the struct type named as the scope, in every game file
  that uses it, and the member's declaration in that type's definition. Needs
  pycparser (see notes/reconcile/README.md for the shell).

Refused, before anything is written: a new name that is not an identifier, a
C keyword, or already in use anywhere in src/, include/, linker_scripts/ or the
linked ELF (an SDK name, another symbol); two rows with the same old or the
same new name; renaming a function that still has a GLOBAL_ASM pragma (its .s
file is named after it); an old name found nowhere (unless the new one is, in
which case the row is already applied); a name symbol_addrs.txt defines
twice (splat's "Duplicate symbol detected").

Comments are renamed along with the code, on purpose: a comment that says
func_8013FCDC about the function now called jalloc would be stale. Notes
(notes/**) are history and are not touched; the tables map their names.

After a batch: `make objcheck` (notes/reconcile/objcheck.py maps every renamed
symbol back to the name the baseline was taken with, through these same
tables), then a clean split and `make verify`.
"""
import glob
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.abspath(__file__)))
SYMS = os.path.join(ROOT, "linker_scripts", "symbol_addrs.txt")
HARD = os.path.join(ROOT, "linker_scripts", "hardcoded_syms.txt")
AUTO = [os.path.join(ROOT, "linker_scripts", f) for f in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt")]
ELF = os.path.join(ROOT, "build", "glover.elf")
KINDS = ("func", "var", "static", "type", "member")
KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if
inline int long register return short signed sizeof static struct switch typedef union unsigned void volatile
while main""".split())
ADDR = re.compile(r"^(?:func|D)_([0-9A-F]{8})$")
APPEND_HEAD = "// Names given by tools/rename.py (notes/names/*.tsv) to symbols the\n" \
              "// generated assembly still refers to.\n"


def blank(text):
    """Comments and the insides of string literals turned into spaces, so that
    a collision is a clash in the code and not an English word in a comment."""
    out, i, n = [], 0, len(text)
    while i < n:
        c = text[i]
        if text.startswith("/*", i):
            j = text.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append(re.sub(r"[^\n]", " ", text[i:j]))
            i = j
        elif text.startswith("//", i):
            j = text.find("\n", i)
            j = n if j < 0 else j
            out.append(" " * (j - i))
            i = j
        elif c == '"' or c == "'":
            j = i + 1
            while j < n and text[j] != c and text[j] != "\n":
                j += 2 if text[j] == "\\" else 1
            out.append(c + " " * (min(j, n) - i - 1) + (c if j < n else ""))
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def word(name):
    return re.compile(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % re.escape(name))


class Row:
    def __init__(self, path, lineno, kind, old, new, scope, evidence):
        self.path, self.lineno = path, lineno
        self.kind, self.old, self.new, self.scope, self.evidence = kind, old, new, scope, evidence

    def where(self):
        return "%s:%d" % (os.path.relpath(self.path, ROOT), self.lineno)


def read_tables(paths):
    rows = []
    for p in paths:
        for i, ln in enumerate(open(p), 1):
            ln = ln.rstrip("\n")
            if not ln.strip() or ln.lstrip().startswith("#"):
                continue
            f = ln.split("\t")
            if len(f) < 4:
                sys.exit("%s:%d: want kind, old, new, scope[, evidence] separated by tabs" % (p, i))
            f += [""] * (5 - len(f))
            kind, old, new, scope, ev = (x.strip() for x in f[:5])
            if kind not in KINDS:
                sys.exit("%s:%d: unknown kind %r" % (p, i, kind))
            rows.append(Row(p, i, kind, old, new, scope if scope not in ("", "-") else None, ev))
    return rows


def source_files():
    out = []
    for pat in ("src/**/*.c", "src/**/*.h", "src/**/*.s", "src/**/*.inc", "include/**/*.h"):
        out += glob.glob(os.path.join(ROOT, pat), recursive=True)
    return sorted(set(out))


def elf_names():
    sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
    try:
        import objcheck
        return set(objcheck.elf_symbols(ELF))
    except Exception:
        return set()


def asm_mentions(names):
    """Which of `names` the generated assembly refers to."""
    found = set()
    files = glob.glob(os.path.join(ROOT, "asm", "**", "*.s"), recursive=True)
    if not files:
        return None
    pat = re.compile(r"(?<![A-Za-z0-9_])(%s)(?![A-Za-z0-9_])" % "|".join(re.escape(n) for n in names)) if names else None
    if pat is None:
        return found
    for f in files:
        for m in pat.finditer(open(f, errors="replace").read()):
            found.add(m.group(1))
    return found


def classify(rows, texts):
    """-> {row: 'pending'|'applied'|'absent'}"""
    state = {}
    for r in rows:
        if r.kind == "member":
            state[r] = "pending"          # decided by retype at apply time
            continue
        scope_files = [p for p in texts if r.kind != "static" or os.path.relpath(p, ROOT) == r.scope]
        has_old = any(word(r.old).search(texts[p]) for p in scope_files)
        has_new = any(word(r.new).search(texts[p]) for p in scope_files)
        state[r] = "pending" if has_old else ("applied" if has_new else "absent")
    return state


def validate(rows, texts, state, merge=False):
    problems = duplicate_syms(texts[SYMS])
    seen_old, seen_new = {}, {}
    elf = elf_names()
    for r in rows:
        if not re.match(r"^[A-Za-z_][A-Za-z0-9_]*$", r.new):
            problems.append("%s: %r is not an identifier" % (r.where(), r.new))
        if r.new in KEYWORDS:
            problems.append("%s: %r is a keyword (or `main`, which gcc treats specially)" % (r.where(), r.new))
        key = (r.kind == "member" and r.scope, r.old)
        if key in seen_old:
            problems.append("%s: %s is renamed twice (also %s)" % (r.where(), r.old, seen_old[key].where()))
        seen_old[key] = r
        nkey = (r.kind == "member" and r.scope, r.new)
        if nkey in seen_new:
            problems.append("%s: %s is the new name of two rows (also %s)" % (r.where(), r.new, seen_new[nkey].where()))
        seen_new[nkey] = r
        if r.kind in ("static", "member") and not r.scope:
            problems.append("%s: %s needs a scope" % (r.where(), r.kind))
        if r.kind == "member":
            continue
        if state[r] == "absent":
            problems.append("%s: %s is found nowhere%s" % (r.where(), r.old, "" if r.kind != "static" else " in " + r.scope))
        if state[r] == "pending":
            # the new name must be free: in the sources, the linker scripts, the ELF.
            # With --merge a row half applied (a merged file still spells the
            # old name) may meet its own new name; nothing else may.
            for p, t in texts.items():
                if word(r.new).search(t) and word(r.new).search(blank(t) if p.endswith((".c", ".h", ".txt")) else t):
                    if merge:
                        print("note: %s: %s and %s both present (half applied); applying" % (r.where(), r.old, r.new))
                    else:
                        problems.append("%s: %s is already used in %s (after a merge: --merge)" % (
                            r.where(), r.new, os.path.relpath(p, ROOT)))
                    break
            if r.new in elf and r.kind != "type" and not merge:
                problems.append("%s: %s is a symbol of the linked ELF" % (r.where(), r.new))
            if r.kind in ("func", "static"):
                for p, t in texts.items():
                    if re.search(r"GLOBAL_ASM\(.*%s" % re.escape(r.old), t):
                        problems.append("%s: %s still has a GLOBAL_ASM pragma (%s)" % (r.where(), r.old, os.path.relpath(p, ROOT)))
    return problems


def apply_words(rows, texts):
    changed = {}
    glob_rows = [r for r in rows if r.kind in ("func", "var", "type")]
    if glob_rows:
        m = {r.old: r.new for r in glob_rows}
        pat = re.compile(r"(?<![A-Za-z0-9_])(%s)(?![A-Za-z0-9_])" % "|".join(
            re.escape(o) for o in sorted(m, key=len, reverse=True)))
        for p, t in texts.items():
            if p == SYMS or p == HARD:
                if not any(r.kind in ("func", "var") for r in glob_rows):
                    continue
                mm = {r.old: r.new for r in glob_rows if r.kind in ("func", "var")}
                pp = re.compile(r"(?<![A-Za-z0-9_])(%s)(?![A-Za-z0-9_])" % "|".join(
                    re.escape(o) for o in sorted(mm, key=len, reverse=True)))
                u = pp.sub(lambda mo: mm[mo.group(1)], t)
            else:
                u = pat.sub(lambda mo: m[mo.group(1)], t)
            if u != t:
                changed[p] = u
    for r in rows:
        if r.kind != "static":
            continue
        p = os.path.join(ROOT, r.scope)
        t = changed.get(p, texts[p])
        u = word(r.old).sub(r.new, t)
        if u != t:
            changed[p] = u
    return changed


def sym_line(name, text):
    return re.search(r"^\s*%s\s*=" % re.escape(name), text, re.M)


def duplicate_syms(text):
    """Names symbol_addrs.txt defines more than once (splat refuses them)."""
    seen, dups = {}, []
    for i, ln in enumerate(text.splitlines(), 1):
        m = re.match(r"^\s*([A-Za-z_][A-Za-z0-9_]*)\s*=", ln)
        if not m:
            continue
        if m.group(1) in seen:
            dups.append("linker_scripts/symbol_addrs.txt:%d: %s is defined again (first on line %d)" % (
                i, m.group(1), seen[m.group(1)]))
        else:
            seen[m.group(1)] = i
    return dups


def linker_additions(rows, texts):
    """Lines to append to symbol_addrs.txt for address-named symbols the asm still uses.
    Nothing for a row whose new name already has a line (a row half applied by
    a merge: the line came in with the other branch). An address no object
    defines (splat lists it in undefined_*_auto.txt, e.g. a fixed RDRAM
    address) gets a line without `defined:True`, so that the next split emits
    the new name there instead."""
    cand = [r for r in rows if r.kind in ("func", "var", "static") and ADDR.match(r.old)
            and not sym_line(r.old, texts[SYMS]) and not sym_line(r.new, texts[SYMS])]
    if not cand:
        return []
    auto = ""
    for f in AUTO:
        if os.path.exists(f):
            auto += open(f).read()
    used = asm_mentions([r.old for r in cand])
    if used is None:
        sys.exit("rename.py: no asm/ to check which symbols the assembly uses; run make split first")
    out = []
    for r in cand:
        addr = ADDR.match(r.old).group(1)
        if sym_line(r.old, auto):
            out.append("%s = 0x%s;%s" % (r.new, addr, " // type:func" if r.old.startswith("func_") else ""))
        elif r.old in used:
            out.append("%s = 0x%s;%s // defined:True" % (r.new, addr, " // type:func" if r.old.startswith("func_") else ""))
    return [ln.replace("; // type:func // defined:True", "; // type:func defined:True") for ln in out]


def apply_members(rows):
    rows = [r for r in rows if r.kind == "member"]
    if not rows:
        return 0
    sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
    try:
        import retype
    except ImportError as e:
        sys.exit("rename.py: member renames need pycparser (notes/reconcile/README.md): %s" % e)
    n = 0
    by_type = {}
    for r in rows:
        by_type.setdefault(r.scope, {})[r.old] = r.new
    files = sorted(os.path.relpath(p, ROOT) for p in glob.glob(os.path.join(ROOT, "src", "code_*.c")))
    for typ, mapping in by_type.items():
        for f in files:
            if not re.search(r"\b%s\b" % re.escape(typ), open(os.path.join(ROOT, f)).read()) and \
                    not re.search(r'#include\s+"structs.h"', open(os.path.join(ROOT, f)).read()):
                continue
            try:
                k, problems = retype.rename_members(f, typ, mapping)
            except SystemExit as e:
                if "no struct type" not in str(e):
                    print("  %s: %s" % (f, e))
                continue
            for pr in problems:
                print("  PROBLEM " + pr)
            if k:
                print("  %s: %d member access(es) of %s" % (f, k, typ))
            n += k
        # Accesses the parser did not place (it misses some): through a global
        # that include/variables.h declares with this type, by name.
        gl = re.findall(r"^extern\s+%s\s+\**\s*(\w+)" % re.escape(typ),
                        open(os.path.join(ROOT, "include", "variables.h")).read(), re.M)
        for g in gl:
            for f in files:
                path = os.path.join(ROOT, f)
                t = open(path).read()
                u = t
                for o, nn in mapping.items():
                    u, k = re.subn(r"(\b%s(?:\[[^\]]*\])?\s*(?:\.|->)\s*)%s\b" % (re.escape(g), re.escape(o)),
                                   lambda mo: mo.group(1) + nn, u)
                    if k:
                        print("  %s: %d access(es) of %s.%s by the global's name" % (f, k, g, o))
                        n += k
                if u != t:
                    open(path, "w").write(u)
        # the definition: whichever header or file defines `} typ;` with the member
        for p in source_files():
            t = open(p).read()
            span = re.search(r"typedef\s+(?:struct|union)\b[^;{]*\{(?:[^{}]|\{[^{}]*\})*\}\s*%s\s*;" % re.escape(typ), t)
            if not span:
                continue
            body = span.group(0)
            new = body
            for o, nn in mapping.items():
                new = re.sub(r"(?<![A-Za-z0-9_.>])%s(?=\s*(\[[^\]]*\]\s*)*[;,:])" % re.escape(o), nn, new)
            if new != body:
                open(p, "w").write(t[:span.start()] + new + t[span.end():])
                print("  definition of %s in %s" % (typ, os.path.relpath(p, ROOT)))
    return n


def main(argv):
    if len(argv) < 2 or argv[0] not in ("check", "apply", "status"):
        sys.exit(__doc__)
    cmd, tables = argv[0], [a for a in argv[1:] if a != "--merge"]
    merge = "--merge" in argv
    rows = read_tables(tables)
    texts = {p: open(p).read() for p in source_files() + [SYMS, HARD]}
    state = classify(rows, texts)
    if cmd == "status":
        for r in rows:
            print("%-8s %-7s %-24s -> %-28s %s" % (state[r], r.kind, r.old, r.new, r.scope or ""))
        return
    problems = validate(rows, texts, state, merge)
    if problems:
        print("\n".join(problems))
        sys.exit("rename.py: %d problem(s); nothing written" % len(problems))
    todo = [r for r in rows if state[r] == "pending"]
    done = [r for r in rows if state[r] == "applied"]
    if cmd == "check":
        print("rename.py: %d row(s) to apply, %d already applied" % (len(todo), len(done)))
        return
    adds = linker_additions(todo, texts)
    changed = apply_words(todo, texts)
    for p, t in changed.items():
        open(p, "w").write(t)
    if adds:
        t = open(SYMS).read()
        if APPEND_HEAD not in t:
            t = t.rstrip("\n") + "\n" + APPEND_HEAD
        t = t.rstrip("\n") + "\n" + "\n".join(adds) + "\n"
        open(SYMS, "w").write(t)
    nm = apply_members(todo)
    print("rename.py: %d row(s) applied (%d already were), %d file(s) changed, %d symbol_addrs.txt line(s) added%s" % (
        len(todo), len(done), len(changed), len(adds), (", %d member access(es)" % nm) if nm else ""))
    if adds or any(p in (SYMS, HARD) for p in changed):
        print("rename.py: linker_scripts/ changed -- verify from a clean split")


if __name__ == "__main__":
    main(sys.argv[1:])
