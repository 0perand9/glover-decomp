#!/usr/bin/env python3
"""
Move one global's declaration into include/variables.h and take the local
declarations of it out of the game files, then prove no object changed.

    var.py show  D_X                  every declaration of it
    var.py try   D_X [options]        apply, rebuild, report, undo
    var.py land  D_X [options]        apply, objcheck, make verify, commit
    var.py auto  D_X D_Y ...          land each that every file declares alike;
                                       anything else is skipped and reported
    var.py check                       the .bss rule (see include/variables.h), on a built
                                       tree: for every file that defines its own .bss,
                                       (1) all of its uninitialised globals are declared
                                       in one header, in the order it defines them, or
                                       none are; (2) in its preprocessed text (build/X.i)
                                       they are first declared in the order it defines
                                       them. The names come from the object, so a
                                       renamed global is checked like a D_ one.
    var.py bss   FILE                  declare ALL of FILE's uninitialised globals, in
                                       one step (the only way one of them gets in)

    options:
      --decl 'extern T D_X[];'   the declaration to share, when the files differ
      --note 'text'              comment written above it in variables.h
      --msg 'text'               paragraph added to the commit message

`auto` only takes a symbol whose declarations all spell the same type; where
they differ the type has to be decided first (--decl), and the decision is
accepted only if every object is still identical.

Run inside the project's nix-shell, from the repository root.
"""
import glob
import os
import re
import struct
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import proto as P
sys.path.insert(0, os.path.join(os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__)))), "tools", "refactor"))
import hparse  # noqa: E402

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


def defining_files():
    """Files whose object defines its own .bss: the Makefile marks them."""
    out = []
    for ln in open(os.path.join(ROOT, "Makefile")):
        m = re.match(r"^build/(src/\S+\.c)\.o:\s*COMM_IN_ORDER\s*:=\s*1", ln)
        if m:
            out.append(m.group(1))
    return out


def bss_objects(path):
    """-> [(name, is_global)] of what `path`'s object places in .bss, in
    address order (the order cc1 wrote them, which the ROM fixes), read from
    the built object; None if it is not built."""
    obj = os.path.join(ROOT, "build", path + ".o")
    try:
        d = open(obj, "rb").read()
    except OSError:
        return None
    shoff, = struct.unpack_from(">I", d, 0x20)
    shentsize, shnum, shstrndx = struct.unpack_from(">HHH", d, 0x2E)
    secs = [struct.unpack_from(">10I", d, shoff + i * shentsize) for i in range(shnum)]
    names_off = secs[shstrndx][4]

    def secname(sh):
        return d[names_off + sh[0]:d.index(b"\0", names_off + sh[0])].decode()
    bss = [i for i, sh in enumerate(secs) if secname(sh) == ".bss"]
    out = []
    for sh in secs:
        if sh[1] != 2:               # SHT_SYMTAB
            continue
        st = secs[sh[6]]
        for k in range(sh[5] // 16):
            name, value, size, info, other, shndx = struct.unpack_from(">IIIBBH", d, sh[4] + k * 16)
            if name and shndx in bss and (info & 0xF) in (0, 1):
                n = d[st[4] + name:d.index(b"\0", st[4] + name)].decode()
                out.append((value, n, (info >> 4) == 1))
    return [(n, g) for v, n, g in sorted(out)]


def bss_definitions(path):
    """-> [(name, declaration text)] of the uninitialised globals `path`
    defines, in the order it defines them. The names come from the built
    object when there is one (any name: the naming pass renamed most of
    them), else from the text; the declaration is the definition's own line."""
    raw = open(os.path.join(ROOT, path)).read()
    clean = P.blank_comments(raw).split("\n")
    text, depth = [], 0
    for ln in clean:
        if depth == 0 and ";" in ln and "=" not in ln \
                and not re.match(r"^\s*(extern|static|typedef|#|\}|struct\s+\w+\s*;)", ln):
            m = re.match(r"^([A-Za-z_][\w\s\*]*?[\s\*])(\w+)\s*((?:\[[^\]]*\])*)\s*;", ln)
            if m:
                text.append((m.group(2), "extern %s%s%s;" % (m.group(1), m.group(2), m.group(3))))
        depth += ln.count("{") - ln.count("}")
    objs = bss_objects(path)
    if objs is None:
        return text
    spelled = dict(text)
    names = [n for n, g in objs if g]
    fd = first_declarations(path)
    if fd:
        # the order the file DEFINES them, which is the ROM's; the object's
        # own order follows whatever the last build declared first
        names.sort(key=lambda n: fd[1].get(n, 1 << 30))
    return [(n, spelled.get(n, "extern ? %s;" % n)) for n in names]


def headers():
    """The game's shared headers: include/*.h (not include/PR/)."""
    return sorted(os.path.relpath(h, ROOT) for h in glob.glob(os.path.join(ROOT, "include", "*.h")))


def header_names(which=None):
    """-> [(name, header)] of every file-scope extern, header by header, in text order."""
    out = []
    for h in (which or headers()):
        for k, n, t in hparse.items(open(os.path.join(ROOT, h)).read()):
            if k == "decl" and n and hparse.strip_comments(t).lstrip().startswith("extern"):
                out.append((n, h))
    return out


def first_declarations(path):
    """-> ({name: token index of its first file-scope occurrence},
           {name: token index of its first file-scope occurrence in a
            statement that is not `extern` or `typedef`, i.e. its definition})
    in `path`'s preprocessed text, build/X.i; None if not built. Brace and
    paren depth 0 only, so members and parameters do not count. The first
    occurrence is the declaration cc1 orders a file's .bss by."""
    ipath = os.path.join(ROOT, "build", path[:-2] + ".i")
    try:
        t = open(ipath).read()
    except OSError:
        return None
    t = re.sub(r"^#.*$", "", t, flags=re.M)
    t = re.sub(r'"(?:[^"\\\n]|\\.)*"', '""', t)
    t = re.sub(r"'(?:[^'\\\n]|\\.)*'", "''", t)
    first, defn, depth = {}, {}, 0
    start, kind = True, None
    for i, m in enumerate(re.finditer(r"[A-Za-z_]\w*|[{}()\[\];]", t)):
        x = m.group(0)
        if x in "{([":
            depth += 1
        elif x in "})]":
            depth -= 1
            if depth == 0 and x == "}":
                start = True
        elif x == ";":
            if depth == 0:
                start = True
        elif depth == 0:
            if start:
                kind, start = x, False
            first.setdefault(x, i)
            if kind not in ("extern", "typedef"):
                defn.setdefault(x, i)
    return first, defn


def bss_rule_violations(adding=()):
    """The .bss rule (see include/variables.h): a defining file's uninitialised
    globals are declared in ONE header, all of them in the order the object
    places them, or in none. -> [message]"""
    have = header_names() + [(n, "(adding)") for n in adding]
    bad = []
    for f in defining_files():
        mine = [n for n, _ in bss_definitions(f)]
        decl = [(n, h) for n, h in have if n in mine]
        inside = []
        for n, h in decl:
            if n not in inside:
                inside.append(n)
        if inside and len(inside) != len(mine):
            bad.append("%s defines its own .bss (%d globals). %s would be declared in a header and the other %d not:"
                       " cc1 places a file's .bss in first-declaration order, so that moves %s to the front of"
                       " the file's block and the ROM stops matching. All of them (`var.py bss %s`) or none."
                       % (f, len(mine), ", ".join(inside), len(mine) - len(inside),
                          "it" if len(inside) == 1 else "them", f))
        if inside and len(inside) == len(mine):
            hs = sorted(set(h for n, h in decl))
            if len(hs) > 1 or len(decl) != len(mine):
                bad.append("%s: its .bss globals are declared in more than one place (%s)" % (f, ", ".join(hs)))
            elif inside != mine:
                bad.append("%s: its .bss globals are all in %s but not in the order the file defines them" % (f, hs[0]))
    return bad


def bss_order_violations():
    """What the rule protects, measured directly: for every defining file, its
    .bss names (read from the object) are first declared in the order the file
    DEFINES them (the order the ROM fixes; true of every file at the last
    verified build), in the preprocessed text, headers included. A header
    that declares one of them early shows up here before any build compares
    bytes. -> ([message], [(file, n checked, n function-local)])"""
    bad, seen = [], []
    for f in defining_files():
        objs = bss_objects(f)
        fd = first_declarations(f)
        if objs is None or fd is None:
            bad.append("%s: not built (build/%s.o and its .i are needed)" % (f, f))
            continue
        first, defn = fd
        names = [n for n, g in objs if n in defn]
        local = [n for n, g in objs if n not in defn]
        want = sorted(names, key=lambda n: defn[n])
        got = sorted(names, key=lambda n: first[n])
        if got != want:
            k = next(i for i, (a, b) in enumerate(zip(got, want)) if a != b)
            bad.append("%s: defines its .bss %s... but first declares %s...: a header declares one of its"
                       " uninitialised globals ahead of where the file first did, and cc1 places .bss in"
                       " first-declaration order" % (f, ", ".join(want[k:k + 3]), ", ".join(got[k:k + 3])))
        seen.append((f, len(names), len(local)))
    return bad, seen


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
    bad = bss_rule_violations([name])
    if bad:
        raise SystemExit("REFUSED: " + " ".join(bad))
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


def cmd_bss(path):
    """Declare ALL of a defining file's uninitialised globals in the header, in
    one step, each spelled as the file defines it; verify; commit."""
    if path not in defining_files():
        raise SystemExit("%s is not marked COMM_IN_ORDER in the Makefile" % path)
    if P.sh("git status --porcelain -- src include").stdout.strip():
        raise SystemExit("tree has uncommitted changes in src/ or include/")
    defs = bss_definitions(path)
    have = [n for n, _ in header_names()]
    touched = [HEADER]
    for name, decl in defs:
        if name not in have:
            insert_header(name, re.sub(r"\s+", " ", decl), None)
    # other files' own externs of the same globals go (a differing type is a
    # compile error, which is the report)
    for name, decl in defs:
        for f in P.game_files():
            if f == path or f in P.FROZEN:
                continue
            sts = statements(f, name)
            if not sts:
                continue
            lines = open(os.path.join(ROOT, f)).read().split("\n")
            for (a, b, base, decls, k, trailing) in reversed(sts):
                rest = decls[:k] + decls[k + 1:]
                if rest:
                    lines[a:b + 1] = ["extern %s %s;" % (base, ", ".join(rest))]
                else:
                    del lines[a:b + 1]
            open(os.path.join(ROOT, f), "w").write("\n".join(lines))
            if f not in touched:
                touched.append(f)
    rc, log = P.make("objcheck")
    if rc == 0:
        rc, log = P.make("verify")
        if "build matches baserom byte-for-byte" not in log:
            rc = 1
    if rc != 0:
        errs = P.compile_errors(log)
        P.undo(touched)
        print("FAIL bss %s" % path)
        for e in errs[:10] + ["  differs: " + d for d in P.differing(log)]:
            print("  " + e)
        return 1
    P.sh("git add " + " ".join(touched))
    subprocess.run(["git", "commit", "-q", "-m", "variables.h: all %d uninitialised globals %s defines, in address order (the .bss rule)\n\n%s\n\nmake objcheck: every object identical. make verify: byte-for-byte."
                    % (len(defs), path, "\n".join(d for _, d in defs))], cwd=ROOT)
    print("LANDED the .bss block of %s (%d globals)" % (path, len(defs)))
    return 0


def main():
    a = sys.argv[1:]
    if a and a[0] == "check":
        a = a + [""]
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
    if cmd == "check":
        bad = bss_rule_violations()
        order_bad, seen = bss_order_violations()
        for x in bad:
            print("VIOLATION: " + x)
        for x in order_bad:
            print("ORDER: " + x)
        have = header_names()
        for f, n, nl in seen:
            mine = [x for x, _ in bss_definitions(f)]
            hs = sorted(set(h for x, h in have if x in mine))
            n_in = len(set(x for x, h in have if x in mine))
            print("%s: %d uninitialised globals, %s%s; first-declaration order = definition order over %d names%s"
                  % (f, len(mine), "all" if mine and n_in == len(mine) else ("none" if n_in == 0 else "%d" % n_in),
                     (" in " + ", ".join(hs)) if hs else "", n, (" (%d function-local)" % nl) if nl else ""))
        sys.exit(1 if bad or order_bad else 0)
    if cmd == "bss":
        sys.exit(cmd_bss(names[0]))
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
