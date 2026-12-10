#!/usr/bin/env python3
"""
Move one function's prototype into include/functions.h and take the local
declarations of it out of the game files, then prove no object changed.

    proto.py show  func_X                 where it is defined and declared
    proto.py try   func_X [options]       apply, rebuild, report which objects differ, undo
    proto.py land  func_X [options]       apply, objcheck, make verify, commit
    proto.py auto  func_X func_Y ...      land each; one that fails is undone and logged
    proto.py align func_X                 the prototype cannot move yet (it names a type
                                          that is not shared): make each local declaration
                                          agree with the definition in everything a caller's
                                          code depends on (scalar widths, float against
                                          integer, the return), keeping its pointer spelling

`land`, `auto` and `align` handle a caller that stops matching by themselves:
the files whose objects differ get their own declaration back, marked
PROTOTYPE EXCEPTION with what was measured, and the rest take the shared one.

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
sys.path.insert(0, os.path.join(ROOT, "tools", "refactor"))
import files as GF  # noqa: E402  (the game's files: tools/refactor/files.tsv)
HEADER = "include/functions.h"
# Files another agent is editing: read for evidence, never written. A held file
# keeps its own declarations; a shared one it disagrees with fails to compile
# there, the tool undoes the change, and it waits until the file is free.
FROZEN = set()
PYTHON = os.environ.get("PYTHON", "python3")
LOG = os.path.join(ROOT, "build", "proto_failures.log")


def game_files():
    return sorted(GF.game_files())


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
    """-> {section file: {name: (proto, guarded, [comment lines])}}"""
    secs = {}
    p = os.path.join(ROOT, HEADER)
    if not os.path.exists(p):
        return secs
    cur = None
    guard = None
    pending = []
    in_comment = False
    body = False
    for ln in open(p).read().split("\n"):
        if ln.startswith('#include "structs.h"'):
            body = True
            continue
        if not body:
            continue
        m = re.match(r"^/\* (src/\S+|not defined in C) \*/$", ln)
        if m:
            cur = secs.setdefault(m.group(1), {})
            pending = []
            continue
        if in_comment or ln.startswith("/*"):
            pending.append(ln)
            in_comment = "*/" not in ln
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
            cur[m.group(1)] = (ln, guard is not None, pending)
            pending = []
    return secs


def write_header(secs):
    out = [PREAMBLE]
    for f in sorted(secs):
        if not secs[f]:
            continue
        out.append("/* %s */\n" % f)
        for name in sorted(secs[f], key=lambda n: (not n.startswith("func_"), n)):
            proto, guarded, comment = secs[f][name]
            if comment:
                out.append("\n".join(comment) + "\n")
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
    if d and re.search(r"\bstatic\b", d[2]):
        raise SystemExit("%s: static definition, not a shared prototype" % name)
    # a non-static __inline function has an out-of-line copy other files call
    canon = normalise(proto if proto else re.sub(r"\b(__inline__|__inline|inline)\s+", "", d[2]))
    section = src or "not defined in C"
    touched = []
    desc = []
    orphans = []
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
            marked = marked_at(lines, first, name)
            if not marked:
                lines[first:first] = marker(name, canon, section, why if isinstance(why, str) else why.get(f, ""))
            # the macro has to be seen before functions.h is
            if ("#define LOCAL_PROTOTYPE_%s" % name) not in lines:
                inc = next(i for i, l in enumerate(lines) if l.startswith('#include "functions.h"'))
                lines[inc:inc] = ["#define LOCAL_PROTOTYPE_%s" % name]
            desc.append("  kept   %s: %s" % (f, dd[0][2]))
        else:
            for (a, b, text, trailing) in reversed(dd):
                if trailing and not CROSSREF.search(trailing):
                    lines[a:b + 1] = [trailing]
                else:
                    del lines[a:b + 1]
                # an exception marker left by `align` goes with its declaration
                if a > 0 and marked_at(lines, a, name):
                    k = a - 1
                    while k >= 0 and MARK not in lines[k]:
                        k -= 1
                    if "*/" in lines[a - 1]:
                        del lines[k:a]
                elif not (trailing and not CROSSREF.search(trailing)):
                    moved = take_orphan(lines, a)
                    if moved:
                        orphans.append((f, moved))
                same = normalise(strip_names(text)) == normalise(strip_names(canon))
                desc.append("  %s %s: %s" % ("same  " if same else "was   ", f, text))
        open(path, "w").write("\n".join(lines))
        touched.append(f)
    secs = read_header()
    had = secs.get(section, {}).get(name, (None, None, []))[2]
    # a comment that sat on a removed declaration follows it to the header
    comment = list(had)
    if orphans:
        new = comment_block(orphans)
        if comment:
            comment[-1] = re.sub(r"\s*\*/\s*$", "", comment[-1])
            comment += [" *"] + [re.sub(r"^/\* ", " * ", new[0])] + new[1:]
        else:
            comment = new
    secs.setdefault(section, {})[name] = (canon, bool(keep), comment)
    write_header(secs)
    touched.append(HEADER)
    return canon, section, desc, touched


MARK = "PROTOTYPE EXCEPTION"
CROSSREF = re.compile(r"^/\*[^*]*\b(as|in|per|see|from|matches)\s+(src/(game/|audio/|sn/)?)?(code_[0-9A-F]{8}|[a-z]\w*)\.c[^*]*\*/$")


def marked_at(lines, a, name):
    """Is the declaration at line index `a` under an exception marker of its
    own? The marker has to name the function: a neighbour's marker within the
    same dozen lines once made a declaration look like an exception."""
    above = "\n".join(lines[max(0, a - 12):a])
    return MARK in above and re.search(r"\b%s\b" % re.escape(name), above) is not None


def marker(name, canon, section, why):
    note = ["/* %s (notes/reconcile/EXCEPTIONS.md). %s is defined" % (MARK, name),
            " * `%s` in %s." % (canon.rstrip(";"), section)]
    for w in wrap(why, 74):
        note.append(" * " + w)
    note[-1] += " */"
    return note


def marked_files(name):
    out = []
    for f in game_files():
        _, dd = find(f, name)
        if dd:
            lines = open(os.path.join(ROOT, f)).read().split("\n")
            if marked_at(lines, dd[0][0], name):
                out.append(f)
    return out


def measured(log, canon):
    """{source file: sentence} for every object the log says differs."""
    out = {}
    cur = None
    for l in log.split("\n"):
        m = re.match(r"^DIFFERS\s+build/(\S+)\.o", l)
        if m:
            cur = m.group(1)
            out[cur] = {"text": "", "funcs": ""}
            continue
        if cur:
            m = re.match(r"^\s+section \.text\s+baseline \[\S+ \S+ (\S+) .*now \[\S+ \S+ (\S+) ", l)
            if m:
                a, b = int(m.group(1), 16), int(m.group(2), 16)
                out[cur]["text"] = ("the object's .text is 0x%X bytes against the ROM's 0x%X" % (b, a)) if a != b else "same length, different words"
            m = re.match(r"^\s+functions whose bytes or relocations changed: (.*)$", l)
            if m:
                out[cur]["funcs"] = m.group(1)
    res = {}
    for f, v in out.items():
        res[f] = "Measured: with that prototype in scope %s no longer match%s (%s)." % (
            v["funcs"] or "this object's functions", "es" if v["funcs"] and "," not in v["funcs"] else "",
            v["text"] or "sections differ")
    return res


def take_orphan(lines, a):
    """A declaration was just deleted at index a. If a comment block sat directly
    above it and nothing is left under that block, cut the block out and return
    its text (one string, paragraphs kept apart by blank strings in the list);
    otherwise None. A block with something still under it stays where it is."""
    if a == 0 or not lines[a - 1].rstrip().endswith("*/"):
        return None
    if a < len(lines) and lines[a].strip() and not lines[a].lstrip().startswith("/*"):
        return None
    k = a - 1
    while k >= 0 and "/*" not in lines[k]:
        k -= 1
    if k < 0 or not lines[k].startswith("/*"):
        return None
    block = lines[k:a]
    text = []
    for l in block:
        l = re.sub(r"^\s*/\*+\s?", "", l)
        l = re.sub(r"\s*\*+/\s*$", "", l)
        l = re.sub(r"^\s*\*\s?", "", l)
        text.append(l.rstrip())
    del lines[k:a]
    if 0 < k < len(lines) and not lines[k].strip() and not lines[k - 1].strip():
        del lines[k]
    return text


def comment_block(paras):
    """[(source file, [text lines])] -> comment lines for a header."""
    out = []
    for i, (src, text) in enumerate(paras):
        body = [t for t in text]
        if src:
            body[-1] = (body[-1] + " (%s)" % src.replace("src/", "")).strip()
        for j, t in enumerate(body):
            out.append((" * " + t).rstrip() if out else ("/* " + t).rstrip())
        if i + 1 < len(paras):
            out.append(" *")
    if out:
        out[-1] += " */"
    return out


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


def confirm_differs(log):
    """An object that differs is measured a SECOND time from nothing before it
    is believed: every intermediate of that source is deleted and the object
    rebuilt. -> (rc, log) of the second measurement.

    Why: a batch once reported a difference that a re-run did not show
    (D_8029011C in code_8011AB30.c; cause not found, the compiler is
    deterministic when measured alone). A marker written on one measurement
    put a false entry on the exceptions list. Disagreements between the two
    measurements are appended to build/remeasured.log."""
    objs = differing(log)
    for o in objs:
        stem = os.path.join(ROOT, o[:-len(".c.o")])
        for ext in (".c.o", ".i", ".raw.s", ".fixed.s", ".s", ".stripped.c", ".d"):
            try:
                os.remove(stem + ext)
            except OSError:
                pass
    rc2, log2 = make("objcheck")
    still = set(differing(log2))
    gone = [o for o in objs if o not in still]
    if gone:
        with open(os.path.join(ROOT, "build", "remeasured.log"), "a") as f:
            for o in gone:
                f.write("first measurement differed, second (clean object) did not: %s\n" % o)
        print("  NOTE: %s differed on the first measurement and NOT on the second, from a clean object;"
              " the second is taken" % ", ".join(gone))
    return rc2, log2


def compile_errors(log):
    return [l for l in log.split("\n") if re.search(r"\.[ch]:\d+: (?!warning)", l) and "previous declaration" not in l][:12]


def cmd_try(name, proto, keep, why, land):
    dirty = sh("git status --porcelain -- src include").stdout.strip()
    if dirty:
        raise SystemExit("tree has uncommitted changes in src/ or include/:\n" + dirty)
    keep = tuple(sorted(set(keep) | set(marked_files(name))))
    canon, section, desc, touched = apply(name, proto, keep, why)
    rc, log = make("objcheck")
    auto_kept = {}
    if rc != 0 and differing(log) and not compile_errors(log):
        rc, log = confirm_differs(log)
    if rc != 0 and differing(log) and not compile_errors(log):
        # some callers are byte-exact only with their own declaration: keep those
        auto_kept = measured(log, canon)
        undo(touched)
        keep = tuple(sorted(set(keep) | set(auto_kept)))
        canon, section, desc, touched = apply(name, proto, keep, auto_kept)
        rc, log = make("objcheck")
    if rc != 0:
        bad = differing(log)
        errs = compile_errors(log)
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
        for f, w in auto_kept.items():
            print("  EXCEPTION %s: %s" % (f, w))
        return 0
    rc, log = make("verify")
    if rc != 0 or "build matches baserom byte-for-byte" not in log:
        undo(touched)
        print("FAIL %s: objcheck passed but make verify did not" % name)
        return 1
    msg = ["functions.h: %s%s" % (name, (" (%d caller%s kept on a local declaration)" % (len(keep), "" if len(keep) == 1 else "s")) if keep else ""),
           "", canon, "defined in %s." % section, ""]
    msg += ["Local declarations removed (same = already the definition's, was = differed):"] if desc else []
    msg += desc
    for f in keep:
        w = auto_kept.get(f) or (why if isinstance(why, str) else "")
        msg += ["", "PROTOTYPE EXCEPTION %s: %s" % (f, w or "marked earlier, see the comment at the declaration.")]
    msg += ["", "make objcheck: every object identical. make verify: byte-for-byte."]
    sh("git add " + " ".join(touched))
    r = subprocess.run(["git", "commit", "-q", "-m", "\n".join(msg)], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        print("commit failed: " + r.stdout + r.stderr)
        return 1
    print("LANDED %s  %s  (%d files)%s" % (name, canon, len(touched) - 1, ("  EXCEPTIONS: " + ",".join(keep)) if keep else ""))
    return 0


def params(proto):
    m = re.match(r"^(.*?)\b(\w+)\s*\((.*)\)\s*;?$", proto.strip())
    ret, name, args = m.group(1).strip(), m.group(2), m.group(3).strip()
    ret = re.sub(r"^(extern|static)\s+", "", ret)
    if args in ("void", ""):
        return ret, name, []
    return ret, name, [a.strip() for a in split_args(args)]


def is_ptr(t):
    return "*" in t or "[" in t


def ptype(param):
    """A parameter's type with its name dropped."""
    if param == "...":
        return param
    m = re.match(r"^(.*?[\s\*])(\w+)((?:\[[^\]]*\])*)$", param)
    if m and re.search(r"\w", m.group(1)):
        return (m.group(1).strip() + (" *" if m.group(3) else "")).strip()
    return param


def aligned(canon, local):
    """The local declaration with the definition's scalars. None if the counts differ."""
    cr, name, cp = params(canon)
    lr, _, lp = params(local)
    if len(cp) != len(lp):
        return None
    out = []
    for c, l in zip(cp, lp):
        if c == "..." or l == "...":
            out.append(c)
        elif is_ptr(ptype(c)):
            out.append(l if is_ptr(ptype(l)) else re.sub(r"^.*?(\w+)$", r"void *\1", c))
        else:
            out.append(c)
    if is_ptr(cr):
        ret = lr if is_ptr(lr) else "void *"
    else:
        ret = cr
    ret = ret if ret.endswith("*") else ret + " "
    return "%s%s(%s);" % (ret, name, ", ".join(out) if out else "void")


def cmd_align(name):
    dirty = sh("git status --porcelain -- src include").stdout.strip()
    if dirty:
        raise SystemExit("tree has uncommitted changes in src/ or include/:\n" + dirty)
    defs, _ = survey(name)
    if len(defs) != 1:
        raise SystemExit("%s: %d definitions" % (name, len(defs)))
    src, d = defs[0]
    canon = normalise(re.sub(r"\b__inline\s+", "", d[2]))

    def run(skip):
        desc, touched, manual = [], [], []
        for f in game_files():
            if f == src or f in FROZEN:
                continue
            _, dd = find(f, name)
            if not dd:
                continue
            path = os.path.join(ROOT, f)
            lines = open(path).read().split("\n")
            changed = False
            for (a, b, text, trailing) in reversed(dd):
                if marked_at(lines, a, name):
                    continue
                new = aligned(canon, text)
                if new is None:
                    manual.append("  COUNT  %s: %s" % (f, text))
                    continue
                if strip_names(new) == strip_names(text):
                    continue
                if f in skip:
                    lines[a:a] = marker(name, canon, src, skip[f])
                    desc.append("  kept   %s: %s" % (f, text))
                else:
                    ext = "extern " if lines[a].lstrip().startswith("extern") else ""
                    lines[a:b + 1] = [ext + new + ((" " + trailing) if trailing else "")]
                    desc.append("  %s: %s  ->  %s" % (f, text, new))
                changed = True
            if changed:
                open(path, "w").write("\n".join(lines))
                touched.append(f)
        return desc, touched, manual

    desc, touched, manual = run({})
    for m in manual:
        print(m)
    if not touched:
        print("NOTHING %s: every local declaration already agrees in what a caller depends on" % name)
        return 0
    rc, log = make("objcheck")
    kept = {}
    if rc != 0 and differing(log) and not compile_errors(log):
        rc, log = confirm_differs(log)
    if rc != 0 and differing(log) and not compile_errors(log):
        kept = measured(log, canon)
        undo(touched)
        desc, touched, manual = run(kept)
        rc, log = make("objcheck")
    if rc != 0:
        undo(touched)
        print("FAIL align %s  %s" % (name, canon))
        for l in desc + ["  " + e for e in compile_errors(log)] + ["  differs: " + b for b in differing(log)]:
            print(l)
        return 1
    rc, log = make("verify")
    if rc != 0 or "build matches baserom byte-for-byte" not in log:
        undo(touched)
        print("FAIL align %s: objcheck passed but make verify did not" % name)
        return 1
    msg = ["%s: callers' declarations agree with the definition%s" % (name, (" (%d kept as exceptions)" % len(kept)) if kept else ""),
           "", canon, "defined in %s. The prototype names a type that is not shared yet, so" % src,
           "it stays in the files for now; what a caller's code depends on now agrees.", ""] + desc
    for f, w in kept.items():
        msg += ["", "PROTOTYPE EXCEPTION %s: %s" % (f, w)]
    msg += manual and ([""] + ["Not touched, argument count differs:"] + manual) or []
    msg += ["", "make objcheck: every object identical. make verify: byte-for-byte."]
    sh("git add " + " ".join(touched))
    subprocess.run(["git", "commit", "-q", "-m", "\n".join(msg)], cwd=ROOT, capture_output=True, text=True)
    print("ALIGNED %s  (%d files)%s" % (name, len(touched), ("  EXCEPTIONS: " + ",".join(kept)) if kept else ""))
    for l in desc:
        print(l)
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
    elif cmd == "align":
        bad = 0
        for n in names:
            try:
                bad += cmd_align(n)
            except SystemExit as e:
                print("SKIP %s: %s" % (n, e))
            sys.stdout.flush()
        sys.exit(1 if bad else 0)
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
