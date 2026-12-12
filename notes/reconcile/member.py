#!/usr/bin/env python3
"""
Turn a global that is really a member of a larger object into that member, in
every file that declares it as a symbol of its own, and let the ROM judge.

    member.py SYMBOL CONTAINER PATH [--type T] [--only FILE,FILE] [--dry]

    --type T   a file that does not declare CONTAINER gets `extern T CONTAINER;`

    member.py D_8029030C D_802902D8 unk34
        every `D_8029030C` becomes `D_802902D8.unk34`, the extern goes, and
        each file's object is compared with the baseline

Under this compiler a member and a free-standing global compile differently as
soon as a function touches the object twice (notes/history/func_8016A058/HANDOFF.md,
"The vector-access mechanism"), so a file that is byte-identical after the
change is a file whose code is consistent with the member form, and a file
that is not keeps its own extern, marked FREE-STANDING EXCEPTION with what
was measured. Files are tried one at a time; the commit holds the ones that
passed and the markers for the ones that did not.

The container must be declared with its struct type (in include/variables.h,
or in the file). A file that declares the container some other way, or that
uses SYMBOL with a type the member does not have, is reported and left.

Needs pycparser, cpp and the project toolchain: run it in a shell that has
both (nix-shell with shell.nix's inputs and python3.withPackages pycparser).
"""
import os
import re
import subprocess
import sys

sys.path.insert(0, os.path.dirname(os.path.abspath(__file__)))
import inventory as I
import proto as P
import retype as R
import var as V

ROOT = I.ROOT
MARK = "FREE-STANDING EXCEPTION"


CONT_TYPE = None


def member_type(rec, path):
    t = rec
    for part in re.findall(r"[A-Za-z_]\w*|\[\d+\]", path):
        if part.startswith("["):
            t = t.of
            continue
        lay = I.layout(t)
        for o, s, n, ft in lay[2]:
            if n == part:
                t = ft
                break
        else:
            return None
    return t


def replace_code(text, sym, expr, array0):
    """Replace the identifier outside comments and strings. -> (text, n, leftovers)"""
    clean = P.blank_comments(text)
    out, last, n, odd = [], 0, 0, 0
    for m in re.finditer(r"(?<![A-Za-z0-9_])%s(?![A-Za-z0-9_])" % re.escape(sym), clean):
        end = m.end()
        if array0:
            m2 = re.match(r"\s*\[\s*0\s*\]", clean[end:])
            if m2:
                end += m2.end()
            else:
                odd += 1
        out.append(text[last:m.start()])
        out.append(expr)
        last = end
        n += 1
    out.append(text[last:])
    return "".join(out), n, odd


def try_file(f, sym, cont, path, dry):
    """-> (status, detail). status: done / skip / differs"""
    tu = I.load(f)
    d = tu.file_syms.get(sym)
    base = re.sub(r"\[.*$", "", cont)       # the container may be written D_X[0]
    c = tu.file_syms.get(base)
    if base == sym and d is not None and not isinstance(d.t, I.Rec) and not (isinstance(d.t, I.Arr) and isinstance(d.t.of, I.Rec)):
        c = None                             # the object's own name, used for its first member
    if d is None:
        return "skip", "not declared"
    if c is None or not isinstance(c.t, I.Rec) and not (isinstance(c.t, I.Arr) and isinstance(c.t.of, I.Rec)):
        cont_rec = None
    else:
        cont_rec = c.t if isinstance(c.t, I.Rec) else c.t.of
    add_decl = None
    if cont_rec is None:
        # not declared here: declare it, with the shared type named by --type
        if c is None and CONT_TYPE:
            cont_rec = R.shared_rec(tu, CONT_TYPE)
            add_decl = "extern %s %s%s;" % (CONT_TYPE, base, "[]" if base != cont else "")
            if R.shared_decl_in_scope(tu, base):
                add_decl = ""                # variables.h already declares it
        if cont_rec is None:
            return "skip", "%s is %s here" % (cont, ("declared `%s`" % I.spell(c.t, cont)) if c else "not declared")
    mt = member_type(cont_rec, path)
    if mt is None:
        return "skip", "%s has no member %s" % (cont_rec.name, path)
    return finish(f, tu, d, sym, cont, path, mt, add_decl, dry)


def try_element(f, sym, cont, path, dry):
    """CONTAINER is an array of scalars and PATH is `[n]`: D_8029018C is D_80290188[1]."""
    tu = I.load(f)
    d = tu.file_syms.get(sym)
    c = tu.file_syms.get(cont)
    if d is None or c is None or not isinstance(c.t, I.Arr):
        return "skip", "%s is not declared as an array here" % cont
    return finish(f, tu, d, sym, cont, path, c.t.of, None, dry)


def finish(f, tu, d, sym, cont, path, mt, add_decl, dry):
    array0 = False
    why = R.compatible(d.t, mt)
    if why not in (None, "sign"):
        if isinstance(d.t, I.Arr) and R.compatible(d.t.of, mt) in (None, "sign"):
            array0 = True          # the scalar-as-array spelling: D[0] is the member
        else:
            return "skip", "declared `%s`, the member is `%s`" % (I.spell(d.t, sym), I.spell(mt))
    expr = ("%s%s" if path.startswith("[") else "%s.%s") % (cont, path)
    full = os.path.join(ROOT, f)
    text = open(full).read()
    sts = V.statements(f, sym)
    if not sts:
        return "skip", "declared in a header"
    lines = text.split("\n")
    insert_at = None
    for (a, b, base, decls, k, trailing) in reversed(sts):
        rest = decls[:k] + decls[k + 1:]
        if rest:
            lines[a:b + 1] = ["extern %s %s;%s" % (base, ", ".join(rest), (" " + trailing) if trailing else "")]
        else:
            del lines[a:b + 1]
            P.take_orphan(lines, a)
        if add_decl:
            insert_at = a
    new, n, odd = replace_code("\n".join(lines), sym, expr, array0)
    if add_decl and insert_at is not None:
        nl = new.split("\n")
        nl[insert_at:insert_at] = [add_decl]
        new = "\n".join(nl)
    if odd:
        return "skip", "declared as an array and used other than as [0] (%d place(s))" % odd
    # a pointer member whose pointee the header leaves incomplete: this file's
    # own pointee type completes it
    retag = None
    if isinstance(mt, I.Ptr) and isinstance(mt.to, I.Rec) and mt.to.fields is None and mt.to.tag \
            and isinstance(d.t, I.Ptr) and isinstance(d.t.to, I.Rec) and d.t.to.fields is not None \
            and not d.t.to.origin.startswith("include/") and d.t.to.tag != mt.to.tag:
        retag = (d.t.to.name, d.t.to.tag, mt.to.tag)
    if dry:
        return "done", "%d use(s)%s%s" % (n, " (array spelling [0])" if array0 else "", (", %s takes the tag %s" % (retag[0], retag[2])) if retag else "")
    open(full, "w").write(new)
    if retag:
        try:
            R.set_tag(f, *retag)
        except SystemExit as e:
            open(full, "w").write(text)
            return "skip", str(e)
    rc, log = P.make("objcheck")
    if rc != 0 and P.differing(log) and not P.compile_errors(log):
        rc, log = P.confirm_differs(log)        # measured twice, the second from a clean object
    if rc == 0:
        return "done", "%d use(s)%s" % (n, " (was the array spelling [0])" if array0 else "")
    errs = P.compile_errors(log)
    detail = P.measured(log, "")
    open(full, "w").write(text)
    if errs:
        return "skip", "does not compile as a member: " + errs[0].split(": ", 1)[-1]
    key = f.replace(".c", ".c")
    msg = detail.get(f, "the object differs")
    msg = msg.replace("with that prototype in scope ", "as %s " % expr).replace("Measured:", "Measured twice, the second time from a clean object:")
    return "differs", msg


def mark(f, sym, expr, msg):
    full = os.path.join(ROOT, f)
    sts = V.statements(f, sym)
    lines = open(full).read().split("\n")
    a = sts[0][0]
    if ("0x%s is" % sym[2:]) in "\n".join(lines[max(0, a - 10):a]):
        return
    note = ["/* %s (notes/reconcile/EXCEPTIONS.md). 0x%s is %s" % (MARK, sym[2:], expr)]
    for w in P.wrap("in the files that can say so. " + msg, 74):
        note.append(" * " + w)
    note[-1] += " */"
    lines[a:a] = note
    open(full, "w").write("\n".join(lines))


def main():
    global CONT_TYPE
    a = sys.argv[1:]
    only, dry = None, False
    pos = []
    i = 0
    while i < len(a):
        if a[i] == "--only":
            only = set(a[i + 1].split(","))
            i += 2
        elif a[i] == "--type":
            CONT_TYPE = a[i + 1]
            i += 2
        elif a[i] == "--dry":
            dry = True
            i += 1
        else:
            pos.append(a[i])
            i += 1
    if len(pos) != 3:
        sys.exit(__doc__)
    sym, cont, path = pos
    expr = ("%s%s" if path.startswith("[") else "%s.%s") % (cont, path)
    if not dry and P.sh("git status --porcelain -- src include").stdout.strip():
        raise SystemExit("tree has uncommitted changes in src/ or include/")
    done, skipped, differs = [], [], []
    for f in P.game_files():
        if only and f not in only and os.path.basename(f) not in only:
            continue
        if not V.statements(f, sym):
            continue
        if f in P.FROZEN:
            print("held     %s: another agent is editing it" % f)
            skipped.append((f, "held by another agent"))
            continue
        status, detail = (try_element if path.startswith("[") else try_file)(f, sym, cont, path, dry)
        print("%-8s %s: %s" % (status, f, detail))
        sys.stdout.flush()
        {"done": done, "skip": skipped, "differs": differs}[status].append((f, detail))
    if dry or not (done or differs):
        return
    for f, msg in differs:
        mark(f, sym, expr, msg)
    rc, log = P.make("verify")
    if rc != 0 or "build matches baserom byte-for-byte" not in log:
        P.sh("git checkout -- src")
        raise SystemExit("make verify failed after the change; undone")
    msg = ["%s is %s%s" % (sym if sym != re.sub(r"\[.*$", "", cont) else sym + " as a scalar", expr, (" (%d file%s kept on the free-standing symbol)" % (len(differs), "" if len(differs) == 1 else "s")) if differs else ""), ""]
    msg += ["Member now, object identical:"] + ["  %s: %s" % x for x in done] if done else []
    if differs:
        msg += ["", "%s, marked at the extern:" % MARK] + ["  %s: %s" % x for x in differs]
    if skipped:
        msg += ["", "Left as it is (not attempted):"] + ["  %s: %s" % x for x in skipped]
    msg += ["", "make objcheck: every object identical. make verify: byte-for-byte."]
    P.sh("git add -u src")
    r = subprocess.run(["git", "commit", "-q", "-m", "\n".join(msg)], cwd=ROOT, capture_output=True, text=True)
    print(("COMMITTED %s" % msg[0]) if r.returncode == 0 else "NOT COMMITTED (nothing changed): %s" % msg[0])


if __name__ == "__main__":
    main()
