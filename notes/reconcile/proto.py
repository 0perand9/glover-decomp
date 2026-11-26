#!/usr/bin/env python3
"""
Move one function's prototype into include/functions.h and take the local
declarations of it out of the game files, then prove no object changed.

    proto.py show  func_X                 where it is defined and declared
    proto.py try   func_X [options]       apply, rebuild, report which objects differ, undo
    proto.py land  func_X [options]       apply, objcheck, make verify, commit
    proto.py auto  func_X func_Y ...      land each; one that fails is undone and logged

    options:
      --proto 'T f(...)'      use this prototype instead of the definition's
      --keep FILE[,FILE]      leave FILE's own declaration (a listed exception);
                              the header's prototype is guarded by
                              LOCAL_PROTOTYPE_<name>, which FILE defines
      --why 'text'            the measurement that justifies --keep (goes into the
                              marker comment in FILE and the commit message)

The definition is the truth: the prototype written to the header is the
definition's own first line. Under this compiler a prototype changes the
caller's code (argument narrowing, float against double passing), so a caller
that is byte-exact with a different declaration may stop matching with the
right one. That is what `try` measures.

The two files other agents are editing are never touched (FROZEN below); their
declarations stay in the inventory until they are free.

Run inside the project's nix-shell, from the repository root.
"""
import os
import re
import subprocess
import sys

ROOT = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
HEADER = "include/functions.h"
FROZEN = {"src/code_801B7B40.c"}
PYTHON = os.environ.get("PYTHON", "python3")
LOG = os.path.join(ROOT, "notes", "reconcile", "proto_failures.log")


def game_files():
    out = []
    for f in sorted(os.listdir(os.path.join(ROOT, "src"))):
        if re.match(r"code_[0-9A-F]{8}\.c$", f):
            out.append("src/" + f)
    return out


def blank_comments(text):
    """Comments and string contents replaced by spaces; line structure kept."""
    out = []
    i, n = 0, len(text)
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
        elif c in "\"'":
            j = i + 1
            while j < n and text[j] != c:
                j += 2 if text[j] == "\\" else 1
            out.append(c + re.sub(r"[^\n]", " ", text[i + 1:j]) + c)
            i = j + 1
        else:
            out.append(c)
            i += 1
    return "".join(out)


def find(path, name):
    """-> (definition or None, [declarations]); each is (first line, last line, text), 0-based."""
    raw = open(os.path.join(ROOT, path)).read()
    lines = raw.split("\n")
    clean = blank_comments(raw).split("\n")
    depth = 0
    defn, decls = None, []
    pat = re.compile(r"^\s*(?:extern\s+|static\s+|__inline\s+)*[A-Za-z_][A-Za-z0-9_]*(?:\s+[A-Za-z_][A-Za-z0-9_]*)*[\s\*]+" + re.escape(name) + r"\s*\(")
    i = 0
    while i < len(clean):
        ln = clean[i]
        if depth == 0 and pat.match(ln) and not ln.lstrip().startswith("#"):
            j = i
            par = 0
            done = None
            while j < len(clean):
                for ch in clean[j]:
                    if ch == "(":
                        par += 1
                    elif ch == ")":
                        par -= 1
                    elif par == 0 and ch in ";{":
                        done = ch
                        break
                if done:
                    break
                j += 1
            text = " ".join(l.strip() for l in clean[i:j + 1])
            if done == ";":
                trailing = lines[j][lines[j].index(";") + 1:] if ";" in lines[j] else ""
                decls.append((i, j, re.sub(r"\s+", " ", text.split(";")[0]).strip() + ";", trailing.strip()))
            elif done == "{":
                defn = (i, j, re.sub(r"\s+", " ", text.split("{")[0]).strip())
        depth += ln.count("{") - ln.count("}")
        i += 1
    return defn, decls


def normalise(proto):
    p = re.sub(r"^\s*extern\s+", "", proto.strip())
    p = re.sub(r"\s+", " ", p)
    p = re.sub(r"\s*\*\s*", " *", p)
    p = re.sub(r"\(\s+", "(", p)
    return p if p.endswith(";") else p + ";"


def survey(name):
    defs, decls = [], []
    for f in game_files():
        d, dd = find(f, name)
        if d:
            defs.append((f, d))
        for x in dd:
            decls.append((f, x))
    return defs, decls


# --------------------------------------------------------------------------
# the header

PREAMBLE = '''#ifndef FUNCTIONS_H
#define FUNCTIONS_H

/* Prototypes of the game's own functions, each written once.
 *
 * A function is here when it is defined in C and some other file calls it.
 * The prototype is the definition's own first line: where a caller used to
 * declare it differently, the caller was changed, and the change was accepted
 * only if the caller's object came out byte-identical (make objcheck).
 *
 * A prototype wrapped in `#ifndef LOCAL_PROTOTYPE_<name>` has callers that are
 * byte-exact only with a different declaration. Those files define the macro
 * and keep their own declaration, marked PROTOTYPE EXCEPTION, with the
 * measurement; notes/reconcile/EXCEPTIONS.md lists them all. That means the
 * original caller saw another declaration or none, and it is recorded rather
 * than forced.
 *
 * Kept in address order, one section per defining file. Every prototype is on
 * ONE line: tools/asm_processor.py takes a wrapped one for a definition.
 * Maintained with notes/reconcile/proto.py.
 */

#include "common.h"
#include "structs.h"

'''
POSTAMBLE = "\n#endif /* FUNCTIONS_H */\n"


def read_header():
    """-> {section file: {name: (proto, guarded)}}"""
    secs = {}
    p = os.path.join(ROOT, HEADER)
    if not os.path.exists(p):
        return secs
    cur = None
    guard = None
    for ln in open(p).read().split("\n"):
        m = re.match(r"^/\* (src/\S+) \*/$", ln)
        if m:
            cur = secs.setdefault(m.group(1), {})
            continue
        m = re.match(r"^#ifndef LOCAL_PROTOTYPE_(\w+)", ln)
        if m:
            guard = m.group(1)
            continue
        if ln.startswith("#endif") and guard:
            guard = None
            continue
        if cur is not None and re.match(r"^[A-Za-z_].*\(.*\);", ln):
            m = re.search(r"(\w+)\s*\(", ln)
            cur[m.group(1)] = (ln, guard is not None)
    return secs


def write_header(secs):
    out = [PREAMBLE]
    for f in sorted(secs):
        if not secs[f]:
            continue
        out.append("/* %s */\n" % f)
        for name in sorted(secs[f], key=lambda n: (not n.startswith("func_"), n)):
            proto, guarded = secs[f][name]
            if guarded:
                out.append("#ifndef LOCAL_PROTOTYPE_%s\n%s\n#endif\n" % (name, proto))
            else:
                out.append(proto + "\n")
        out.append("\n")
    out.append(POSTAMBLE.lstrip("\n"))
    open(os.path.join(ROOT, HEADER), "w").write("".join(out))


# --------------------------------------------------------------------------

def sh(cmd):
    return subprocess.run(cmd, shell=True, cwd=ROOT, capture_output=True, text=True)


def make(target):
    r = sh("make PYTHON=%s %s 2>&1" % (PYTHON, target))
    return r.returncode, r.stdout


def apply(name, proto=None, keep=(), why=""):
    """Edit the tree. -> (description lines, files touched)"""
    defs, decls = survey(name)
    frozen_def = None
    if not defs:
        for f in FROZEN:
            d, _ = find(f, name)
            if d:
                frozen_def = (f, d)
    if len(defs) > 1:
        raise SystemExit("%s: defined in more than one file" % name)
    if not defs and not frozen_def and not proto:
        raise SystemExit("%s: not defined in C; give --proto" % name)
    src, d = defs[0] if defs else (frozen_def if frozen_def else (None, None))
    if d and re.search(r"\b(static|__inline)\b", d[2]):
        raise SystemExit("%s: static or inline definition, not a shared prototype" % name)
    canon = normalise(proto if proto else d[2])
    section = src or "not defined in C"
    touched = []
    desc = []
    for f in game_files():
        if f in FROZEN:
            continue
        _, dd = find(f, name)
        if not dd:
            continue
        path = os.path.join(ROOT, f)
        lines = open(path).read().split("\n")
        if f in keep:
            first = dd[0][0]
            note = ["/* PROTOTYPE EXCEPTION (notes/reconcile/EXCEPTIONS.md). %s is defined" % name,
                    " * `%s` in %s." % (canon.rstrip(";"), section)]
            for w in wrap(why, 74):
                note.append(" * " + w)
            note[-1] += " */"
            # the macro has to be seen before functions.h is
            inc = next(i for i, l in enumerate(lines) if l.startswith('#include "functions.h"'))
            lines[first:first] = note
            lines[inc:inc] = ["#define LOCAL_PROTOTYPE_%s" % name]
            desc.append("  kept   %s: %s" % (f, dd[0][2]))
        else:
            for (a, b, text, trailing) in reversed(dd):
                if trailing:
                    lines[a:b + 1] = [trailing]
                else:
                    del lines[a:b + 1]
                same = normalise(strip_names(text)) == normalise(strip_names(canon))
                desc.append("  %s %s: %s" % ("same  " if same else "was   ", f, text))
        open(path, "w").write("\n".join(lines))
        touched.append(f)
    secs = read_header()
    secs.setdefault(section, {})[name] = (canon, bool(keep))
    write_header(secs)
    touched.append(HEADER)
    return canon, section, desc, touched


def wrap(text, width):
    out, cur = [], ""
    for w in text.split():
        if cur and len(cur) + 1 + len(w) > width:
            out.append(cur)
            cur = w
        else:
            cur = (cur + " " + w).strip()
    if cur:
        out.append(cur)
    return out


def strip_names(proto):
    """Parameter names dropped, so two spellings of one prototype compare equal."""
    m = re.match(r"^(.*?\b\w+\s*)\((.*)\)\s*;?$", proto.strip())
    if not m:
        return proto
    head, args = m.group(1), m.group(2)
    out = []
    for a in split_args(args):
        a = a.strip()
        if a in ("void", "..."):
            out.append(a)
            continue
        m2 = re.match(r"^(.*?[\s\*])(\w+)((?:\[[^\]]*\])*)$", a)
        if m2 and re.search(r"\w", m2.group(1)):
            a = m2.group(1).strip() + ("*" if m2.group(3) else "")
        out.append(re.sub(r"\s+", " ", a).replace(" *", "*"))
    return re.sub(r"^\s*extern\s+", "", head).strip() + "(" + ",".join(out) + ");"


def split_args(s):
    out, depth, cur = [], 0, ""
    for ch in s:
        if ch == "," and depth == 0:
            out.append(cur)
            cur = ""
        else:
            depth += ch in "([" 
            depth -= ch in ")]"
            cur += ch
    out.append(cur)
    return out


def undo(touched):
    sh("git checkout -- " + " ".join(t for t in touched))


def differing(log):
    return re.findall(r"^DIFFERS\s+(\S+)", log, re.M)


def cmd_show(name):
    defs, decls = survey(name)
    for f in FROZEN:
        d, dd = find(f, name)
        if d:
            defs.append((f + " (frozen)", d))
        decls += [(f + " (frozen)", x) for x in dd]
    for f, d in defs:
        print("defined  %s:%d  %s" % (f, d[0] + 1, d[2]))
    for f, x in decls:
        print("declared %s:%d  %s%s" % (f, x[0] + 1, x[2], ("   " + x[3]) if x[3] else ""))


def cmd_try(name, proto, keep, why, land):
    dirty = sh("git status --porcelain -- src include").stdout.strip()
    if dirty:
        raise SystemExit("tree has uncommitted changes in src/ or include/:\n" + dirty)
    canon, section, desc, touched = apply(name, proto, keep, why)
    rc, log = make("objcheck")
    if rc != 0:
        bad = differing(log)
        errs = [l for l in log.split("\n") if re.search(r"(\.c:\d+: (?!warning))|Error \d", l)][:12]
        detail = [l for l in log.split("\n") if l.startswith("    ")]
        undo(touched)
        print("FAIL %s  %s" % (name, canon))
        for l in desc:
            print(l)
        for b in bad:
            print("  differs: " + b)
        for l in detail + errs:
            print("  " + l.strip())
        with open(LOG, "a") as f:
            f.write("FAIL %s  %s\n" % (name, canon))
            for l in desc + ["  differs: " + b for b in bad] + ["  " + l.strip() for l in detail + errs]:
                f.write(l + "\n")
        return 1
    if not land:
        undo(touched)
        print("OK   %s  %s  (not landed)" % (name, canon))
        for l in desc:
            print(l)
        return 0
    rc, log = make("verify")
    if rc != 0 or "build matches baserom byte-for-byte" not in log:
        undo(touched)
        print("FAIL %s: objcheck passed but make verify did not" % name)
        return 1
    msg = ["functions.h: %s" % name, "", canon, "defined in %s." % section, ""]
    msg += ["Local declarations removed (same = already the definition's, was = differed):"] if desc else []
    msg += desc
    if keep:
        msg += ["", "Kept with its own declaration (see notes/reconcile/EXCEPTIONS.md): " + why]
    msg += ["", "make objcheck: every object identical. make verify: byte-for-byte."]
    sh("git add " + " ".join(touched))
    r = subprocess.run(["git", "commit", "-q", "-m", "\n".join(msg)], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        print("commit failed: " + r.stdout + r.stderr)
        return 1
    print("LANDED %s  %s  (%d files)" % (name, canon, len(touched) - 1))
    return 0


def main():
    a = sys.argv[1:]
    if len(a) < 2:
        sys.exit(__doc__)
    cmd, rest = a[0], a[1:]
    proto, keep, why = None, (), ""
    names = []
    i = 0
    while i < len(rest):
        if rest[i] == "--proto":
            proto = rest[i + 1]
            i += 2
        elif rest[i] == "--keep":
            keep = tuple(rest[i + 1].split(","))
            i += 2
        elif rest[i] == "--why":
            why = rest[i + 1]
            i += 2
        else:
            names.append(rest[i])
            i += 1
    if cmd == "show":
        for n in names:
            cmd_show(n)
    elif cmd in ("try", "land"):
        sys.exit(cmd_try(names[0], proto, keep, why, cmd == "land"))
    elif cmd == "auto":
        bad = 0
        for n in names:
            try:
                bad += cmd_try(n, None, (), "", True)
            except SystemExit as e:
                print("SKIP %s: %s" % (n, e))
            sys.stdout.flush()
        sys.exit(1 if bad else 0)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
