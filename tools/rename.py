#!/usr/bin/env python3
"""
Apply a table of renames across the tree, byte-neutrally.

    rename.py check TABLE.tsv...     validate the tables, change nothing
    rename.py apply TABLE.tsv...     apply every row not applied yet
    rename.py apply --merge T.tsv    the same after a merge, where a row may be
                                     half applied (old and new name both present)
    rename.py status TABLE.tsv...    applied / pending / absent / noline, per row (a member
                                     row by its own struct's definition and its accesses)
    rename.py apply --force-members  member rows are re-run even where they look applied

A member row counts as applied (and apply skips it) when its struct's
definition has the new name and no access the parser places on the struct
still spells the old one; that check parses each game file once, where the
rename itself parses per type and file (minutes against a quarter of an hour
for every table). --force-members takes every member row as pending, as
before.

The tables live in notes/names/*.tsv so that a rename can be re-applied
mechanically after a merge: rows already applied are skipped, rows whose old
name is present again (a merged branch that still spells it) are applied
again. Format, one row per line, tab-separated, `#` starts a comment line:

    kind    old             new             scope           evidence
    func    func_8013FCDC   jalloc          -               "Jalloc" in its own messages; allocates ...
    var     D_8025D690      gJalloc         -               ...
    static  func_80139D70   dbgPrint        src/game/x.c    (file-scope function or variable)
    type    GameCtx         Sched           -               ...
    member  unk668          clientList      Sched           (scope: the struct type's name)

A member row's scope follows `type` rows (in any table under notes/names/):
a row scoped to Obj_8014FE88 applies to TexPalAnim once that type is renamed.
What each kind touches:

- func, var: every whole-word occurrence in src/ (C, headers, assembly) and
  include/, and the name in linker_scripts/symbol_addrs.txt and
  hardcoded_syms.txt. If the old name is address-shaped (func_XXXXXXXX,
  D_XXXXXXXX) and the generated asm/ still refers to it while
  symbol_addrs.txt has no line for it, a line `new = 0xXXXXXXXX;` is added at
  the end of symbol_addrs.txt (unless a line for the new name is there
  already; without `defined:True` when no object defines the address -- splat
  lists it in undefined_*_auto.txt, or it is reached only from C and defined
  nowhere), so that the next split writes the new name
  into the assembly and the link still resolves. A change to symbol_addrs.txt
  means the batch must be verified from a clean split.
  An alias row: where hardcoded_syms.txt has the line `old = new;` (the
  game's address-named second names of SDK symbols, `func_801D1C50 =
  osPiStartDma;`), the new name is expected to be in use already; the row
  spells the SDK's name at the game's sites and deletes that line.
- static: the same, inside the one file named as the scope.
- type: whole-word occurrences in src/, lib/ and include/ (typedef names and tags).
- member: type-aware, through notes/reconcile/retype.py: only `.old` / `->old`
  whose left side has the struct type named as the scope, in every game file
  that uses it, and the member's declaration in that type's definition. Needs
  pycparser (see notes/reconcile/README.md for the shell). Every member row
  of the tables given is known to the parser while it types the code, so an
  access that still spells an old member after a merge (its definition
  already has the new name) is found and renamed too. Afterwards every file
  is parsed again and anything left is reported with `!!` (STALE: still the
  old spelling; NOT PARSED: a file the parser failed on; DEFINITION: a
  declarator not found; UNTYPED: an access spelling an old name whose left
  side the parser could not type, for a look by hand), and apply exits
  non-zero for all but UNTYPED.
- In the SDK's and SN's files (SDK_DIRS) only code is renamed, never a
  comment. Whether a row is pending is decided on the code alone: an old
  name left in a comment does not count.

Rename chains: a row a -> b and a later row b -> c (a global named in one
phase, made static and renamed in another) are one chain. A tree that still
spells a goes straight to c; b -> c is applied once a is gone; a -> b counts
as applied when c is present. objcheck.py and symcheck.py follow the same
chains.

Refused, before anything is written: a new name that is not an identifier, a
C keyword, or already in use anywhere in src/, lib/, include/, linker_scripts/ or the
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
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (the game's files: tools/refactor/files.tsv)
SYMS = os.path.join(ROOT, "linker_scripts", "symbol_addrs.txt")
HARD = os.path.join(ROOT, "linker_scripts", "hardcoded_syms.txt")
AUTO = [os.path.join(ROOT, "linker_scripts", f) for f in ("undefined_syms_auto.txt", "undefined_funcs_auto.txt")]
ELF = os.path.join(ROOT, "build", "glover.elf")
KINDS = ("func", "var", "static", "type", "member")
KEYWORDS = set("""auto break case char const continue default do double else enum extern float for goto if
inline int long register return short signed sizeof static struct switch typedef union unsigned void volatile
while main""".split())
ADDR = re.compile(r"^(?:func|D)_([0-9A-F]{8})$")
# The SDK's and SN's sources: a rename may change their code (a game alias they
# declare), never their comments.
# (notes/LIBRARIES.md: libultra with its libaudio and sprite objects and its
# public headers, libgcc, the microcode, libsn; not the IDO audio driver.)
SDK_DIRS = ("lib/libultra/", "lib/libgcc/", "lib/ucode/", "lib/libsn/")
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
    rows = parse_tables(paths)
    follow_types(rows)
    # A chain may continue in another table (player.tsv's D_801EC744 ->
    # gDemoRecordPort, core.tsv's gDemoRecordPort -> sDemoRecordPort): the
    # other tables under notes/names/ link the chains too, so that a table
    # given alone sees where its rows end. Only the tables given are applied.
    given = {os.path.realpath(p) for p in paths}
    others = parse_tables([p for p in sorted(glob.glob(os.path.join(ROOT, "notes", "names", "*.tsv")))
                           if os.path.realpath(p) not in given])
    follow_types(others)
    link_chains(rows + others)
    return rows


def parse_tables(paths):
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
            if kind == "static" and scope and GF.resolve(scope):
                # a file renamed since the row was written (files.tsv): the
                # scope follows it, so an old branch's table still applies
                scope = GF.resolve(scope)
            rows.append(Row(p, i, kind, old, new, scope if scope not in ("", "-") else None, ev))
    return rows


def follow_types(rows):
    """A member row scoped to a struct renamed since (a `type` row in any table
    under notes/names/, or among the tables given) is scoped to the type's
    newest name, so that an old row still finds its definition."""
    tmap = {}
    for p in sorted(glob.glob(os.path.join(ROOT, "notes", "names", "*.tsv"))):
        for ln in open(p):
            f = [x.strip() for x in ln.rstrip("\n").split("\t")]
            if len(f) >= 3 and f[0] == "type" and not ln.lstrip().startswith("#"):
                tmap[f[1]] = f[2]
    for r in rows:
        if r.kind == "type":
            tmap[r.old] = r.new
    for r in rows:
        if r.kind != "member" or not r.scope:
            continue
        s, seen = r.scope, set()
        while s in tmap and s not in seen:
            seen.add(s)
            s = tmap[s]
        r.scope = s


def link_chains(rows):
    """A rename chain: a row a -> b and a later row b -> c (a var named in one
    phase, made static and renamed in another). Each row gets `final`, the name
    its chain ends at, and `pred`, the rows whose new name is its old one.
    Member rows chain within their struct only."""
    by_old = {}
    for r in rows:
        by_old.setdefault((r.kind == "member" and r.scope, r.old), r)
    for r in rows:
        r.pred = []
    for r in rows:
        s = by_old.get((r.kind == "member" and r.scope, r.new))
        r.succ = s if s is not r else None
        if r.succ is not None:
            r.succ.pred.append(r)
    for r in rows:
        seen, cur = {id(r)}, r
        while cur.succ is not None and id(cur.succ) not in seen:
            seen.add(id(cur.succ))
            cur = cur.succ
        r.final, r.final_row = cur.new, cur
    return rows


def effective(r):
    """The row as it is applied: straight to the end of its chain."""
    if r.final == r.new:
        return r
    e = Row(r.path, r.lineno, r.kind, r.old, r.final, r.scope, r.evidence)
    if r.kind == "var" and r.final_row.kind == "static":
        # a global the chain made static: its name lives in that one file now
        e.kind, e.scope = "static", r.final_row.scope
    e.final, e.final_row, e.pred, e.succ = r.final, r.final_row, r.pred, None
    names, cur = [r.old], r
    while cur is not None and cur.new not in names:
        names.append(cur.new)
        cur = cur.succ
    e.chain_names = names
    return e


def source_files():
    out = []
    for pat in ("src/**/*.c", "src/**/*.h", "src/**/*.s", "src/**/*.inc", "include/**/*.h",
                "lib/**/*.c", "lib/**/*.h", "lib/**/*.s", "lib/**/*.inc"):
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


_BLANK = {}


def code_text(p, t):
    """t with comments and string contents blanked, for C, headers and the
    linker scripts; assembly as it is."""
    if not p.endswith((".c", ".h", ".txt")):
        return t
    k = (p, hash(t))
    if k not in _BLANK:
        _BLANK[k] = blank(t)
    return _BLANK[k]


def comment_spans(p, t):
    """[(start, end)] of the comments in t (not the string literals): C and
    headers, and the linker scripts' // and /* */ comments."""
    if not p.endswith((".c", ".h", ".txt")):
        return []
    out, i, n = [], 0, len(t)
    while i < n:
        if t.startswith("/*", i):
            j = t.find("*/", i + 2)
            j = n if j < 0 else j + 2
            out.append((i, j))
            i = j
        elif t.startswith("//", i):
            j = t.find("\n", i)
            j = n if j < 0 else j
            out.append((i, j))
            i = j
        elif t[i] in "\"'" and not p.endswith(".txt"):
            j = i + 1
            while j < n and t[j] != t[i] and t[j] != "\n":
                j += 2 if t[j] == "\\" else 1
            i = j + 1
        else:
            i += 1
    return out


def stale_comments(rows, texts):
    """Old names of func/var/static/type rows left in comments of the game's
    files and the linker scripts (not the SDK's): [(path, offset, row)]."""
    found = []
    for p, t in texts.items():
        if is_sdk(p):
            continue
        rs = [r for r in rows if r.kind in ("func", "var", "static", "type")]
        rs = [r for r in rs if r.kind != "static" or os.path.relpath(p, ROOT) == r.scope]
        rs = [r for r in rs if r.kind != "type" or p not in (SYMS, HARD)]
        rs = [r for r in rs if r.old in t]
        if not rs:
            continue
        spans = comment_spans(p, t)
        if not spans:
            continue
        for r in rs:
            for mo in word(r.old).finditer(t):
                if any(a <= mo.start() < b for a, b in spans):
                    found.append((p, mo.start(), r))
    return found


def report_comments(rows, fix):
    """Old names left in comments (a merge can bring back a comment that still
    spells a renamed symbol, and the row then counts as applied): reported;
    with fix, those whose old name cannot be an English word are renamed."""
    texts = {p: open(p).read() for p in source_files() + [SYMS, HARD]}
    fixed = {}
    n = 0
    for p, off, r in sorted(stale_comments(rows, texts), key=lambda x: (x[0], -x[1])):
        ln = texts[p].count("\n", 0, off) + 1
        where = "%s:%d" % (os.path.relpath(p, ROOT), ln)
        if fix and safe_in_prose(r.old):
            t = fixed.get(p, texts[p])
            fixed[p] = t[:off] + r.new + t[off + len(r.old):]
            print("  comment %s: %s -> %s" % (where, r.old, r.new))
        elif safe_in_prose(r.old):
            print("  !! COMMENT %s: still says %s (now %s); apply --merge renames it" % (where, r.old, r.new))
            n += 1
        else:
            print("  !! COMMENT %s: says %s, the old name of %s; a plain word, left for a look by hand" % (
                where, r.old, r.new))
            n += 1
    for p, t in fixed.items():
        open(p, "w").write(t)
    return n


def safe_in_prose(name):
    """An old name that cannot be an English word in a comment: address-shaped,
    or carrying a digit or an underscore (Unk801E7530, func_X, D_X)."""
    return bool(ADDR.match(name) or re.search(r"[0-9_]", name))


def is_sdk(p):
    return os.path.relpath(p, ROOT).startswith(SDK_DIRS)


def sub_words(pat, fn, p, t):
    """pat.sub(fn, t), but in the SDK's files only outside comments and strings."""
    if not is_sdk(p):
        return pat.sub(fn, t)
    b = code_text(p, t)
    return pat.sub(lambda mo: fn(mo) if b[mo.start():mo.end()] == mo.group(0) else mo.group(0), t)


def classify(rows, texts):
    """-> {row: 'pending'|'applied'|'absent'}. In a chain (a -> b, b -> c) a
    row is applied when its own new name or the chain's last is present, or
    when an earlier row of the chain is pending (applying it goes straight to
    the last name)."""
    state = {}

    def present(name, kind, scope):
        files = [p for p in texts if kind != "static" or os.path.relpath(p, ROOT) == scope]
        return any(word(name).search(code_text(p, texts[p])) for p in files)

    for r in rows:
        if r.kind == "member":
            state[r] = "pending"          # decided by retype at apply time
            continue
        # Comments do not count: an old name left in a comment (here, in an SDK
        # header, in linker_scripts/*.txt) does not make a row pending.
        if present(r.old, r.kind, r.scope):
            state[r] = "pending"
        elif present(r.new, r.kind, r.scope) or (
                r.final != r.new and present(r.final, r.final_row.kind, r.final_row.scope)):
            state[r] = "applied"
        else:
            state[r] = "absent"
    # a middle row whose old name an earlier, pending row is about to produce
    changed = True
    while changed:
        changed = False
        for r in rows:
            if state[r] == "absent" and any(state.get(p) in ("pending", "applied") for p in getattr(r, "pred", [])):
                state[r] = "applied"
                changed = True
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
            r = effective(r)
            if alias_line(r, texts[HARD]):
                continue        # an alias collapsed onto the name it already resolves to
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
                if p == HARD:
                    for r in glob_rows:
                        a = alias_line(r, t)
                        if a:
                            t = t[:a.start()] + t[a.end():]
                mm = {r.old: r.new for r in glob_rows if r.kind in ("func", "var")}
                pp = re.compile(r"(?<![A-Za-z0-9_])(%s)(?![A-Za-z0-9_])" % "|".join(
                    re.escape(o) for o in sorted(mm, key=len, reverse=True)))
                u = pp.sub(lambda mo: mm[mo.group(1)], t)
            else:
                u = sub_words(pat, lambda mo: m[mo.group(1)], p, t)
            if u != texts[p]:
                changed[p] = u
    for r in rows:
        if r.kind != "static":
            continue
        p = os.path.join(ROOT, r.scope)
        t = changed.get(p, texts[p])
        u = sub_words(word(r.old), lambda mo: r.new, p, t)
        if u != t:
            changed[p] = u
    return changed


def sym_line(name, text):
    return re.search(r"^\s*%s\s*=" % re.escape(name), text, re.M)


def alias_line(r, text):
    """hardcoded_syms.txt's `old = new;` line: the old name is a second name of
    the symbol the new one already defines (the game's address-named aliases
    of SDK routines), so the rename collapses the alias onto it."""
    if r.kind not in ("func", "var"):
        return None
    return re.search(r"^[ \t]*%s[ \t]*=[ \t]*%s[ \t]*;[^\n]*\n" % (re.escape(r.old), re.escape(r.new)), text, re.M)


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


def defined_in_src(name, texts):
    """Whether a game or SDK source defines `name`: a file-scope C definition
    (not extern, not a prototype) or an assembly label."""
    c = re.compile(r"^(?!extern\b)(?:static\s+|volatile\s+|const\s+)*[A-Za-z_][^\n;(=]*?(?<![A-Za-z0-9_])%s"
                   r"\s*(?:\[[^\]\n]*\]\s*)*(?:=|;)" % re.escape(name), re.M)
    fn = re.compile(r"^(?!extern\b)[A-Za-z_][^\n;=]*?(?<![A-Za-z0-9_*])\**\s*%s\s*\([^;]*?\)\s*\{" % re.escape(name), re.M)
    lab = re.compile(r"^\s*(?:glabel\s+)?%s:?\s*$" % re.escape(name), re.M)
    for p, t in texts.items():
        if p.endswith(".c") or p.endswith(".h"):
            b = code_text(p, t)
            if c.search(b) or fn.search(b):
                return True
        elif p.endswith(".s") and lab.search(t):
            return True
    return False


def linker_additions(rows, texts, need_asm=True):
    """Lines to append to symbol_addrs.txt for address-named symbols the asm still uses.
    Nothing for a row whose new name already has a line (a row half applied by
    a merge: the line came in with the other branch). An address no object
    defines (splat lists it in undefined_*_auto.txt, e.g. a fixed RDRAM
    address) gets a line without `defined:True`, so that the next split emits
    the new name there instead.

    Rows already applied are checked the same way, under either spelling: a
    merge conflict at the end of symbol_addrs.txt resolved to one side drops
    the other side's lines, and the old name then comes back in the asm (or
    the new one is left undefined) until the line is added again."""
    def names(r):
        # every name of a chain (a -> b -> c): any of them may be the one the
        # tree, the asm or symbol_addrs.txt spells at the moment
        return getattr(r, "chain_names", [r.old, r.new])

    cand = [r for r in rows if r.kind in ("func", "var", "static") and ADDR.match(r.old)
            and not any(sym_line(n, texts[SYMS]) for n in names(r))
            # an alias collapsed onto its target: the target has its own line
            and not alias_line(r, texts[HARD])
            # hardcoded_syms.txt defines it (an alias such as gGaribGpCount =
            # gGaribGpList + 0xD8): a second line would be a duplicate
            and not sym_line(r.new, texts[HARD])]
    if not cand:
        return []
    auto = ""
    for f in AUTO:
        if os.path.exists(f):
            auto += open(f).read()
    used = asm_mentions(sorted({n for r in cand for n in names(r)}))
    if used is None:
        if need_asm:
            sys.exit("rename.py: no asm/ to check which symbols the assembly uses; run make split first")
        print("rename.py: no asm/: symbol_addrs.txt lines checked without the assembly")
        used = set()
    out = []
    for r in cand:
        addr = ADDR.match(r.old).group(1)
        func = " // type:func" if r.old.startswith("func_") else ""
        if any(sym_line(n, auto) for n in names(r)):
            out.append("%s = 0x%s;%s" % (r.new, addr, func))
        elif any(n in used for n in names(r)):
            out.append("%s = 0x%s;%s // defined:True" % (r.new, addr, func))
        elif not any(defined_in_src(n, texts) for n in names(r)):
            # Referenced only from C and defined nowhere: an address outside
            # every segment (a framebuffer, a fixed RDRAM buffer) that the old
            # name reached through undefined_*_auto.txt. Without a line the
            # new name is undefined at the link.
            out.append("%s = 0x%s;%s" % (r.new, addr, func))
    return [ln.replace("; // type:func // defined:True", "; // type:func defined:True") for ln in out]


DEF_RE = r"typedef\s+(?:struct|union)\b[^;{]*\{(?:[^{}]|\{(?:[^{}]|\{[^{}]*\})*\})*\}\s*%s\s*;"
# The module headers define a record as `struct Tag { ... };` and give its
# typedef in include/types.h (`typedef struct Tag Name;`, Tag usually Name).
TAG_DEF_RE = r"(?m)^[ \t]*(?:struct|union)\s+%s\s*\{(?:[^{}]|\{(?:[^{}]|\{[^{}]*\})*\})*\}\s*;"
# A file's own view of a record, scoped by its tag: `typedef struct Tag {...} Name;`.
TYPEDEF_TAG_RE = r"typedef\s+(?:struct|union)\s+%s\s*\{(?:[^{}]|\{(?:[^{}]|\{[^{}]*\})*\})*\}\s*\w+\s*;"
_TAGS = None


def record_tag(typ):
    """The struct tag include/types.h gives the typedef name `typ` (or typ)."""
    global _TAGS
    if _TAGS is None:
        _TAGS = {}
        try:
            for mo in re.finditer(r"^typedef\s+(?:struct|union)\s+(\w+)\s+(\w+)\s*;",
                                  open(os.path.join(ROOT, "include", "types.h")).read(), re.M):
                _TAGS[mo.group(2)] = mo.group(1)
        except OSError:
            pass
    return _TAGS.get(typ, typ)


def find_def(text, typ):
    """The definition of record `typ` in text: `typedef struct {...} typ;` or
    `struct Tag {...};` (a match object), or None."""
    return (re.search(DEF_RE % re.escape(typ), text) or re.search(TAG_DEF_RE % re.escape(record_tag(typ)), text)
            or re.search(TYPEDEF_TAG_RE % re.escape(typ), text))


def member_decl(name):
    # a member's declarator: followed by an array bound, `;`, `,`, `:` (a bit
    # field) or `)` (a function-pointer member, `(*name)(...)`)
    return re.compile(r"(?<![A-Za-z0-9_.>])%s(?=\s*(\[[^\]]*\]\s*)*[;,:)])" % re.escape(name))


def top_level(body, pat):
    """The matches of pat in a struct definition's text that are its own
    members: at its top level or inside an anonymous struct/union member
    (whose members are the struct's), not inside a named nested one
    (CameoInst's `arg.s.unk00` is not CameoInst's unk00)."""
    b = blank(body)
    # each brace block: its open position, close position, and whether it is
    # anonymous (its `}` is followed straight by `;`)
    blocks, stack = [], []
    for i, ch in enumerate(b):
        if ch == "{":
            stack.append(i)
        elif ch == "}" and stack:
            o = stack.pop()
            blocks.append((o, i, re.match(r"\s*;", b[i + 1:]) is not None))
    outer = min(blocks, key=lambda x: x[0]) if blocks else None
    out = []
    for mo in pat.finditer(body):
        inside = [bl for bl in blocks if bl[0] < mo.start() < bl[1] and bl is not outer]
        if outer and outer[0] < mo.start() < outer[1] and all(anon for _, _, anon in inside):
            out.append(mo)
    return out


def sub_top_level(body, pat, new):
    for mo in reversed(top_level(body, pat)):
        body = body[:mo.start()] + new + body[mo.end():]
    return body


def member_state(r, texts):
    """applied / pending / absent for a member row, from its own struct's
    definition (not from any struct that has a member of that name). A record
    several files define for themselves (ObjPlane) is pending if any of them
    still has the old member, applied if any has the new one."""
    seen_new = False
    for p, t in texts.items():
        if not p.endswith((".c", ".h")):
            continue
        ct = code_text(p, t)
        for pat in (DEF_RE % re.escape(r.scope), TAG_DEF_RE % re.escape(record_tag(r.scope)),
                    TYPEDEF_TAG_RE % re.escape(r.scope)):
            for span in re.finditer(pat, ct):
                body = span.group(0)
                if top_level(body, member_decl(r.old)):
                    return "pending"
                if top_level(body, member_decl(r.new)):
                    seen_new = True
    return "applied" if seen_new else "absent"


def member_access_re(names):
    return re.compile(r"(?<![0-9])(?:\.|->)\s*(%s)(?![A-Za-z0-9_])" % "|".join(re.escape(n) for n in sorted(names)))


def classify_members(rows, all_rows, texts):
    """-> {row: 'pending'|'applied'} for the member rows: applied when the
    struct's definition has the new name and no access spells the old one (a
    file the parser types it in, or `g.old` through a global of the type that a
    module header declares); pending otherwise, a definition without either
    name included (apply reports it). The accesses are found with one parse per
    game file that spells `.old` / `->old` for a candidate at all, instead of
    the full rename's parse per type and file."""
    out, cand = {}, []
    for r in rows:
        if r.kind != "member":
            continue
        if member_state(r, texts) == "applied":
            cand.append(r)
        else:
            out[r] = "pending"
    if not cand:
        return out
    files = sorted(GF.game_files())
    code = {f: code_text(os.path.join(ROOT, f), open(os.path.join(ROOT, f)).read()) for f in files}
    spelled = {}
    pat = member_access_re({r.old for r in cand})
    for f in files:
        olds = {mo.group(1) for mo in pat.finditer(code[f])}
        if olds:
            spelled[f] = olds
    left = [r for r in cand if any(r.old in o for o in spelled.values())]
    for r in cand:
        out[r] = "applied"
    if not left:
        return out
    # through a global a module header declares with the type (apply renames
    # those by name)
    for r in left:
        gl = []
        for hp in glob.glob(os.path.join(ROOT, "include", "*.h")):
            gl += re.findall(r"^extern\s+%s\s+\**\s*(\w+)" % re.escape(r.scope), open(hp).read(), re.M)
        for g in gl:
            gp = re.compile(r"\b%s(?:\[[^\]]*\])?\s*(?:\.|->)\s*%s\b" % (re.escape(g), re.escape(r.old)))
            if any(gp.search(code[f]) for f in spelled):
                out[r] = "pending"
    left = [r for r in left if out[r] == "applied"]
    if not left:
        return out
    sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
    try:
        import inventory
        import retype
    except ImportError:
        print("rename.py: no pycparser: %d member row(s) whose definition is renamed are taken as pending "
              "(notes/reconcile/README.md has the shell)" % len(left))
        for r in left:
            out[r] = "pending"
        return out
    inventory.MEMBER_ALIASES.clear()
    for r in all_rows:
        if r.kind == "member":
            inventory.MEMBER_ALIASES.setdefault(r.scope, {})[r.old] = r.new
    by_type = {}
    for r in left:
        by_type.setdefault(r.scope, {})[r.old] = r
    for f in files:
        olds = spelled.get(f, set())
        mine = {typ: {o: r for o, r in m.items() if o in olds and out[r] == "applied"} for typ, m in by_type.items()}
        mine = {typ: m for typ, m in mine.items() if m}
        if not mine:
            continue
        try:
            tu = retype.load(f)
        except BaseException as e:
            if isinstance(e, KeyboardInterrupt):
                raise
            # not parsed: the full rename could not have placed these either;
            # pending, so that apply reports the file
            for m in mine.values():
                for r in m.values():
                    out[r] = "pending"
            continue
        recs = {}
        for typ in mine:
            rec = retype.find_rec(tu, typ)
            if rec is not None:
                recs[id(rec)] = typ
        for rec, m, fl, line, col in tu.refs:
            typ = recs.get(id(rec))
            if typ is not None and fl == f and m in mine[typ]:
                out[mine[typ][m]] = "pending"
    return out


def apply_members(rows, all_rows):
    """-> (accesses renamed, number of loud problems)"""
    rows = [r for r in rows if r.kind == "member"]
    if not rows:
        return 0, 0
    sys.path.insert(0, os.path.join(ROOT, "notes", "reconcile"))
    try:
        import inventory
        import retype
    except ImportError as e:
        sys.exit("rename.py: member renames need pycparser (notes/reconcile/README.md): %s" % e)
    # Every member row of the tables given, applied or not, is known to the
    # parser: an access that still spells an old name after a merge (its
    # struct's definition already has the new one) is typed through it and
    # renamed like any other.
    inventory.MEMBER_ALIASES.clear()
    for r in all_rows:
        if r.kind == "member":
            inventory.MEMBER_ALIASES.setdefault(r.scope, {})[r.old] = r.new
    loud = []
    n = 0
    by_type = {}
    for r in rows:
        by_type.setdefault(r.scope, {})[r.old] = r.new
    files = sorted(GF.game_files())

    def uses(f, typ):
        t = open(os.path.join(ROOT, f)).read()
        return re.search(r"\b%s\b" % re.escape(typ), t) or re.search(r'#include\s+"types.h"', t)

    not_parsed = {}
    for typ, mapping in by_type.items():
        for f in files:
            if not uses(f, typ):
                continue
            try:
                k, problems = retype.rename_members(f, typ, mapping)
            except SystemExit as e:
                if "no struct type" not in str(e):
                    not_parsed[f] = str(e)
                continue
            except Exception as e:
                not_parsed[f] = "%s: %s" % (type(e).__name__, str(e).strip().split("\n")[0])
                continue
            for pr in problems:
                loud.append("NOT RENAMED " + pr)
            if k:
                print("  %s: %d member access(es) of %s" % (f, k, typ))
            n += k
        # Accesses the parser did not place (it misses some): through a global
        # that a module header declares with this type, by name.
        gl = []
        for hp in glob.glob(os.path.join(ROOT, "include", "*.h")):
            gl += re.findall(r"^extern\s+%s\s+\**\s*(\w+)" % re.escape(typ), open(hp).read(), re.M)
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
        # the definition(s): the header's `struct Tag {...};`, a `typedef struct
        # {...} typ;`, or, for a record files define for themselves
        # (ObjPlane), each file's own `typedef struct Tag {...} Name;`
        found, has = False, set()
        for p in source_files():
            t = open(p).read()
            spans = []
            for pat in (DEF_RE % re.escape(typ), TAG_DEF_RE % re.escape(record_tag(typ)),
                        TYPEDEF_TAG_RE % re.escape(typ)):
                spans += [m.span() for m in re.finditer(pat, code_text(p, t))]
            if not spans:
                continue
            found = True
            u = t
            for s, e in sorted(set(spans), reverse=True):
                body = u[s:e]
                new = body
                for o, nn in mapping.items():
                    new = sub_top_level(new, member_decl(o), nn)
                for o, nn in mapping.items():
                    if top_level(new, member_decl(nn)):
                        has.add(o)
                u = u[:s] + new + u[e:]
            if u != t:
                open(p, "w").write(u)
                print("  definition of %s in %s" % (typ, os.path.relpath(p, ROOT)))
        for o, nn in mapping.items():
            if found and o not in has:
                loud.append("DEFINITION: %s.%s -> %s: no definition of %s has a member %s or %s" % (typ, o, nn, typ, o, nn))
        if not found:
            loud.append("DEFINITION: no `typedef struct/union {...} %s;` or `struct %s {...};` found; its members were not renamed there" % (typ, record_tag(typ)))

    # Verification: parse every file that may use the types again and report
    # what still spells an old name, and every access the parser could not type.
    for f in files:
        rel = {typ: mp for typ, mp in by_type.items() if uses(f, typ)}
        if not rel or f in not_parsed:
            continue
        try:
            stale, untyped = retype.leftovers(f, rel)
        except Exception as e:
            not_parsed[f] = "%s: %s" % (type(e).__name__, str(e).strip().split("\n")[0])
            continue
        for line, what, text in stale:
            loud.append("STALE %s:%d: %s still spelled the old way: %s" % (f, line, what, text))
        for line, m, text in untyped:
            loud.append("UNTYPED %s:%d: .%s, left side not typed by the parser (check by hand): %s" % (f, line, m, text))
    for f, why in sorted(not_parsed.items()):
        loud.append("NOT PARSED %s (its member accesses were NOT renamed): %s" % (f, why))
    for ln in loud:
        print("  !! " + ln)
    return n, len([x for x in loud if not x.startswith("UNTYPED")])


def main(argv):
    if len(argv) < 2 or argv[0] not in ("check", "apply", "status"):
        sys.exit(__doc__)
    cmd, tables = argv[0], [a for a in argv[1:] if a not in ("--merge", "--force-members")]
    merge = "--merge" in argv
    force_members = "--force-members" in argv
    rows = read_tables(tables)
    texts = {p: open(p).read() for p in source_files() + [SYMS, HARD]}
    state = classify(rows, texts)
    if not force_members and cmd in ("apply", "status"):
        state.update(classify_members(rows, rows, texts))
    if cmd == "status":
        missing = set(ln.split()[0] for ln in linker_additions(
            [effective(r) for r in rows if state[r] in ("applied", "pending")], texts, need_asm=False))
        for r in rows:
            if r.final in missing:
                print("%-8s %-7s %-24s -> %-28s %s" % ("noline", r.kind, r.old, r.new,
                                                       "(symbol_addrs.txt needs a line: apply adds it)"))
                continue
            st = state[r]
            if r.kind == "member":
                st = member_state(r, texts)
                if st == "applied" and state[r] == "pending":
                    st = "pending"      # the definition is renamed, an access is not
            print("%-8s %-7s %-24s -> %-28s %s" % (st, r.kind, r.old, r.new, r.scope or ""))
        return
    problems = validate(rows, texts, state, merge)
    if problems:
        print("\n".join(problems))
        sys.exit("rename.py: %d problem(s); nothing written" % len(problems))
    todo = [r for r in rows if state[r] == "pending"]
    done = [r for r in rows if state[r] == "applied"]
    if cmd == "check":
        report_comments(rows, False)
        nmem = len([r for r in todo if r.kind == "member"])
        print("rename.py: %d row(s) to apply, %d already applied, %d member row(s) not looked at (status or apply "
              "decides them)" % (len(todo) - nmem, len(done), nmem))
        return
    adds = linker_additions([effective(r) for r in todo + done], texts)
    changed = apply_words([effective(r) for r in todo], texts)
    for p, t in changed.items():
        open(p, "w").write(t)
    if adds:
        t = open(SYMS).read()
        if APPEND_HEAD not in t:
            t = t.rstrip("\n") + "\n" + APPEND_HEAD
        t = t.rstrip("\n") + "\n" + "\n".join(adds) + "\n"
        open(SYMS, "w").write(t)
    nm, nbad = apply_members(todo, rows)
    report_comments(rows, merge)
    print("rename.py: %d row(s) applied (%d already were), %d file(s) changed, %d symbol_addrs.txt line(s) added%s" % (
        len(todo), len(done), len(changed), len(adds), (", %d member access(es)" % nm) if nm else ""))
    if adds or any(p in (SYMS, HARD) for p in changed):
        print("rename.py: linker_scripts/ changed -- verify from a clean split")
    if nbad:
        sys.exit("rename.py: %d member problem(s) above (!!): the tree is written but NOT complete" % nbad)


if __name__ == "__main__":
    main(sys.argv[1:])
