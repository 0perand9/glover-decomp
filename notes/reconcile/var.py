#!/usr/bin/env python3
"""
Move one global's declaration into include/variables.h and take the local
declarations of it out of the game files, then prove no object changed.

    var.py show  D_X                  every declaration of it
    var.py try   D_X [options]        apply, rebuild, report, undo
    var.py land  D_X [options]        apply, objcheck, make verify, commit
    var.py auto  D_X D_Y ...          land each that every file declares alike;
                                       anything else is skipped and reported

    options:
      --decl 'extern T D_X[];'   the declaration to share, when the files differ
      --note 'text'              comment written above it in variables.h
      --msg 'text'               paragraph added to the commit message

`auto` only takes a symbol whose declarations all spell the same type; where
they differ the type has to be decided first (--decl), and the decision is
accepted only if every object is still identical.

Run inside the project's nix-shell, from the repository root.
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proto as P

ROOT = P.ROOT
HEADER = "include/variables.h"


def addr_key(name):
    m = re.match(r"^D_([0-9A-Fa-f]{8})", name)
    return (0, int(m.group(1), 16), name) if m else (1, 0, name)


def statements(path, name):
    """File-scope `extern` statements that declare `name`.
    -> [(first line, last line, base type, [declarators], index of ours, trailing comment)]"""
    raw = open(os.path.join(ROOT, path)).read()
    lines = raw.split("\n")
    clean = P.blank_comments(raw).split("\n")
    out = []
    depth = 0
    i = 0
    while i < len(clean):
        ln = clean[i]
        if depth == 0 and re.match(r"^\s*extern\b", ln):
            j = i
            while ";" not in clean[j] and j + 1 < len(clean):
                j += 1
            text = " ".join(l.strip() for l in clean[i:j + 1])
            body = text[:text.index(";")] if ";" in text else text
            if re.search(r"\b%s\b" % re.escape(name), body) and "=" not in body:
                body = re.sub(r"^\s*extern\s+", "", body)
                parts = P.split_args(body)
                first = parts[0].strip()
                m = re.search(r"[\*\(]", first)
                if m:
                    base, d0 = first[:m.start()].strip(), first[m.start():].strip()
                else:
                    ids = list(re.finditer(r"[A-Za-z_]\w*", first))
                    last = ids[-1]
                    base, d0 = first[:last.start()].strip(), first[last.start():].strip()
                decls = [d0] + [p.strip() for p in parts[1:]]
                mine = [k for k, d in enumerate(decls) if re.search(r"\b%s\b" % re.escape(name), d)]
                is_func = any(re.search(r"\b%s\s*\(" % re.escape(name), decls[k]) for k in mine)
                if mine and not is_func:
                    trailing = lines[j][lines[j].index(";") + 1:].strip() if ";" in lines[j] else ""
                    out.append((i, j, base, decls, mine[0], trailing))
            i = j
            ln = clean[i]
        depth += ln.count("{") - ln.count("}")
        i += 1
    return out


def spelled(base, declarator):
    d = re.sub(r"\s+", " ", declarator).strip()
    d = re.sub(r"\*\s+", "*", d)
    return "extern %s %s;" % (re.sub(r"\s+", " ", base), d)


def survey(name):
    out = []
    for f in P.game_files():
        for st in statements(f, name):
            out.append((f, st))
    return out


def insert_header(name, decl, note, moved=()):
    p = os.path.join(ROOT, HEADER)
    lines = open(p).read().split("\n")
    end = next(i for i, l in enumerate(lines) if l.startswith("#endif /* VARIABLES_H"))
    start = max(i for i, l in enumerate(lines[:end]) if l.startswith("#include")) + 1
    pos = end
    for i in range(start, end):
        m = re.match(r"^extern\b.*?\b(\w+)\s*(?:\[[^\]]*\]\s*)*;", lines[i])
        if not m:
            m2 = re.match(r"^extern\b.*\(\s*\*\s*(\w+)", lines[i])
            if not m2:
                continue
            m = m2
        if m.group(1) == name:
            return          # already declared here: the callers' copies were what had to go
        if addr_key(m.group(1)) > addr_key(name):
            pos = i
            # a comment block directly above belongs to that line
            while pos > start and lines[pos - 1].strip() and not lines[pos - 1].startswith("extern"):
                pos -= 1
            break
    new = []
    if note:
        w = P.wrap(note, 74)
        new.append("")
        new.append("/* " + w[0])
        new += [" * " + x for x in w[1:]]
        new[-1] += " */"
    if moved:
        # comments that sat on the removed declarations follow it here
        if not note:
            new.append("")
        new += list(moved)
    new.append(decl)
    if moved or note:
        new.append("")
    if pos == end:
        # keep one blank line between the last declaration and the #endif
        while pos > start and not lines[pos - 1].strip():
            pos -= 1
        if pos == start:
            new.insert(0, "") if not note else None
    lines[pos:pos] = new
    end = next(i for i, l in enumerate(lines) if l.startswith("#endif /* VARIABLES_H"))
    if lines[end - 1].strip():
        lines.insert(end, "")
    out = []
    for l in lines:
        if not l.strip() and out and not out[-1].strip():
            continue
        out.append(l)
    open(p, "w").write("\n".join(out))


def apply(name, decl, note):
    sv = survey(name)
    if not sv:
        raise SystemExit("%s: no extern declaration in any game file" % name)
    spell = sorted({spelled(st[2], st[3][st[4]]) for f, st in sv})
    if decl is None:
        if len(spell) != 1:
            raise SystemExit("declared %d ways: %s" % (len(spell), " | ".join(spell)))
        decl = spell[0]
    decl = re.sub(r"\s+", " ", decl.strip())
    desc, touched = [], []
    orphans = []
    for f in P.game_files():
        if f in P.FROZEN:
            continue
        sts = statements(f, name)
        if not sts:
            continue
        path = os.path.join(ROOT, f)
        lines = open(path).read().split("\n")
        for (a, b, base, decls, k, trailing) in reversed(sts):
            was = spelled(base, decls[k])
            desc.append("  %s %s: %s" % ("same  " if was == decl else "was   ", f, was))
            rest = decls[:k] + decls[k + 1:]
            if trailing and P.CROSSREF.search(trailing) and not rest:
                trailing = ""
            if rest:
                lines[a:b + 1] = ["extern %s %s;%s" % (base, ", ".join(rest), (" " + trailing) if trailing else "")]
            elif trailing:
                lines[a:b + 1] = [trailing]
            else:
                del lines[a:b + 1]
                text = P.take_orphan(lines, a)
                if text:
                    orphans.append((f, text))
        open(path, "w").write("\n".join(lines))
        touched.append(f)
    insert_header(name, decl, note, P.comment_block(orphans))
    touched.append(HEADER)
    return decl, sorted(desc), touched


def cmd_show(name):
    for f, st in survey(name):
        print("%s:%d  %s%s" % (f, st[0] + 1, spelled(st[2], st[3][st[4]]), ("   " + st[5]) if st[5] else ""))


def cmd_try(name, decl, note, msg_extra, land):
    dirty = P.sh("git status --porcelain -- src include").stdout.strip()
    if dirty:
        raise SystemExit("tree has uncommitted changes in src/ or include/:\n" + dirty)
    decl, desc, touched = apply(name, decl, note)
    rc, log = P.make("objcheck")
    if rc != 0:
        bad = P.differing(log)
        errs = [l for l in log.split("\n") if re.search(r"(\.[ch]:\d+: (?!warning))|Error \d", l)][:12]
        detail = [l for l in log.split("\n") if l.startswith("    ")]
        P.undo(touched)
        print("FAIL %s  %s" % (name, decl))
        for l in desc + ["  differs: " + b for b in bad] + ["  " + l.strip() for l in detail + errs]:
            print(l)
        return 1
    if not land:
        P.undo(touched)
        print("OK   %s  %s  (not landed)" % (name, decl))
        for l in desc:
            print(l)
        return 0
    rc, log = P.make("verify")
    if rc != 0 or "build matches baserom byte-for-byte" not in log:
        P.undo(touched)
        print("FAIL %s: objcheck passed but make verify did not" % name)
        return 1
    msg = ["variables.h: %s" % name, "", decl, ""]
    if msg_extra:
        msg += P.wrap(msg_extra, 76) + [""]
    msg += ["Local declarations removed (same = already this, was = differed):"] + desc
    msg += ["", "make objcheck: every object identical. make verify: byte-for-byte."]
    P.sh("git add " + " ".join(touched))
    r = subprocess.run(["git", "commit", "-q", "-m", "\n".join(msg)], cwd=ROOT, capture_output=True, text=True)
    if r.returncode != 0:
        print("commit failed: " + r.stdout + r.stderr)
        return 1
    print("LANDED %s  %s  (%d files)" % (name, decl, len(touched) - 1))
    return 0


def main():
    a = sys.argv[1:]
    if len(a) < 2:
        sys.exit(__doc__)
    cmd, rest = a[0], a[1:]
    decl = note = msg = None
    names = []
    i = 0
    while i < len(rest):
        if rest[i] in ("--decl", "--note", "--msg"):
            if rest[i] == "--decl":
                decl = rest[i + 1]
            elif rest[i] == "--note":
                note = rest[i + 1]
            else:
                msg = rest[i + 1]
            i += 2
        else:
            names.append(rest[i])
            i += 1
    if cmd == "show":
        for n in names:
            cmd_show(n)
    elif cmd in ("try", "land"):
        sys.exit(cmd_try(names[0], decl, note, msg, cmd == "land"))
    elif cmd == "auto":
        bad = 0
        for n in names:
            try:
                bad += cmd_try(n, None, None, None, True)
            except SystemExit as e:
                print("SKIP %s: %s" % (n, e))
            sys.stdout.flush()
        sys.exit(1 if bad else 0)
    else:
        sys.exit(__doc__)


if __name__ == "__main__":
    main()
