#!/usr/bin/env python3
"""
Merge a decompiled function from a scratch .c file into its cluster source.

    tools/integrate.py <cluster> <batchdir> <func>[:<absorbed>,...] ...

The splitter cuts functions at internal jump targets, so one real function often
spans several .s files. List the extra ones after a colon and their pragmas are
removed along with the main one:

    tools/integrate.py code_8014F400 /tmp/batch2 func_8014F400:func_8014F4A4,func_8014F4FC

Each batch file is self-contained: includes, typedefs, externs, macros and one
function. This merges the function body into src/<cluster>.c and carries over
only the declarations that file does not already have.

Lessons baked in, each from a build that broke:
  * declarations go AFTER the last typedef, so they can name those types
  * "#define" blocks (including line-continued ones) must come across too, or a
    macro used as a function becomes an undefined symbol at link time
  * a declaration line may carry a trailing comment, so "endswith(';')" is not a
    valid test for one
  * an extern for a function defined in this file is dropped; the definition is
    the declaration, and a hand-written prototype can disagree with it
  * a symbol already declared here wins, so conflicting types are resolved once
    in the cluster file rather than per batch file
"""
import os
import re
import sys


def decl_name(text):
    """The symbol a declaration declares: handles vars, arrays and prototypes."""
    m = re.search(r'\b([A-Za-z_]\w*)\s*\(', text)
    if m:
        return m.group(1)
    m = re.search(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*;\s*$', text)
    return m.group(1) if m else None


def code_of(line):
    """The line with any trailing /* ... */ comment removed."""
    return re.sub(r'/\*.*?\*/\s*$', '', line).strip()


def split_batch(path, func):
    text = open(path).read()
    m = re.search(r'^[A-Za-z_][A-Za-z0-9_ \*]*\b%s\s*\(' % re.escape(func), text, re.M)
    if not m:
        raise SystemExit("error: %s does not define %s" % (path, func))
    return text[:m.start()], text[m.start():].rstrip() + "\n"


def fields(text):
    """Normalised (type, declarator) pairs for a struct/union body.

    Two agents describing the same record rarely spell it the same way: one
    writes "f32 x, y, z;" on one line, another writes three lines carrying
    offset comments. Comparing text calls those different and renames one
    copy -- and then an assignment between the two fails to compile even
    though the layout is identical. Comparing fields sees they are the same.

    Returns None for anything not shaped like a plain struct/union body
    (enums, bitfields, function pointers), so the caller falls back to text.
    """
    if '{' not in text or '}' not in text:
        return None
    if re.match(r'\s*typedef\s+enum', text):
        return None
    body = text[text.index('{') + 1:text.rindex('}')]
    body = re.sub(r'/\*.*?\*/', ' ', body, flags=re.S)
    body = re.sub(r'//[^\n]*', ' ', body)
    out = []
    for decl in body.split(';'):
        decl = ' '.join(decl.split())
        if not decl:
            continue
        parts = decl.split(',')
        head = parts[0].rsplit(' ', 1)
        if len(head) != 2:
            return None
        base, first = head
        for d in [first] + parts[1:]:
            d = d.strip()
            stars = ''
            while d.startswith('*'):
                stars += '*'
                d = d[1:].strip()
            out.append((base.strip() + stars, d))
    return out or None


def main():
    if len(sys.argv) < 4:
        raise SystemExit(__doc__)
    cluster, batchdir = sys.argv[1], sys.argv[2]
    funcs, absorbed = [], {}
    for spec in sys.argv[3:]:
        name, _, extra = spec.partition(':')
        funcs.append(name)
        absorbed[name] = [e for e in extra.split(',') if e]
    srcpath = "src/%s.c" % cluster
    src = open(srcpath).read()

    defined = set(re.findall(
        r'^[A-Za-z_][A-Za-z0-9_ \*]*?\b(func_[0-9A-F]+)\s*\([^;{]*\)\s*\{', src, re.M))
    present = set(code_of(l) for l in src.splitlines())

    # Names already defined here. Uses the same shapes as the extraction below,
    # so a single-line "typedef struct {...} Gfx;" is recognised too.
    typenames = set(re.findall(r'\}\s*(\w+)\s*;', src)) | \
                set(re.findall(r'^typedef\s+[^{;]*?\b(\w+)\s*;\s*$', src, re.M))
    have = {}
    for l in src.splitlines():
        c = code_of(l)
        if c.startswith('extern'):
            n = decl_name(c)
            if n:
                have[n] = c
    def norm(t):
        # Collapse whitespace, and drop an optional struct/union/enum tag so
        # "typedef struct Gfx {...} Gfx;" and "typedef struct {...} Gfx;" --
        # structurally identical -- are not treated as a collision.
        t = re.sub(r'\b(struct|union|enum)\s+\w+\s*\{', r'\1 {', t)
        return " ".join(t.split())

    existing_types = {}
    for m in re.finditer(
            r'typedef\s+(?:struct|union|enum)\s*\w*\s*\{.*?\}\s*(\w+)\s*;'
            r'|^typedef\s+[^;{}]+?\**\s*(\w+)\s*;', src, re.S | re.M):
        existing_types[m.group(1) or m.group(2)] = m.group(0)

    existing_macros = {}
    for m in re.finditer(r'^#define\s+(\w+)(?:[^\n]*\\\n)*[^\n]*$', src, re.M):
        existing_macros[m.group(1)] = norm(m.group(0))

    decls, macros, typedefs, bodies = [], [], [], {}
    renames = {}
    conflicts = []
    for f in funcs:
        pre, body = split_batch(os.path.join(batchdir, f + ".c"), f)
        # Both typedef shapes, in source order. A plain "typedef void *OSMesg;"
        # is as load-bearing as a struct -- dropping it makes every struct that
        # uses the name fail to parse, and the error points at the struct, not
        # at the missing line.
        for tm in re.finditer(
                r'^typedef\s+(?:struct|union|enum)\s*\w*\s*\{.*?\}\s*(\w+)\s*;'
                r'|^typedef\s+[^;{}]+?\**\s*(\w+)\s*;', pre, re.S | re.M):
            name, text = (tm.group(1) or tm.group(2)), tm.group(0)
            if name in existing_types:
                prior_t = existing_types[name]
                fa, fb = fields(text), fields(prior_t)
                if norm(text) == norm(prior_t) or (fa is not None and fa == fb):
                    continue                      # same layout, already have it
                # Same name, different layout. Rename this file's copy so the
                # two cannot be confused; unifying them is a deliberate later
                # decision, not something to guess at during a merge.
                newname = "%s_%s" % (name, f[5:])
                # Rename every occurrence, not just the "} Name;" tail: the
                # struct TAG and any self-referential "struct Name *" inside
                # must move too, or the renamed copy still collides with the
                # original and the file fails to compile with "redefinition
                # of struct Name".
                text = re.sub(r'\b%s\b' % re.escape(name), newname, text)
                pre = re.sub(r'\b%s\b' % re.escape(name), newname, pre)
                body = re.sub(r'\b%s\b' % re.escape(name), newname, body)
                renames[name] = newname
                conflicts.append("%s: typedef %s renamed to %s" % (f, name, newname))
                name = newname
            # Several files in one batch often carry the same helper type. If a
            # renamed copy matches one already taken, point at that instead of
            # emitting a second identical definition under a third name.
            twin = None
            ft = fields(text)
            if ft is not None:
                for other, otext in existing_types.items():
                    if other != name and fields(otext) == ft:
                        twin = other
                        break
            if twin is not None:
                pre = re.sub(r'\b%s\b' % re.escape(name), twin, pre)
                body = re.sub(r'\b%s\b' % re.escape(name), twin, body)
            elif name not in typenames:
                typenames.add(name)
                existing_types[name] = text
                typedefs.append(text)
        for tm in re.finditer(r'^typedef\s+[^{;]*?\b(\w+)\s*;\s*$', pre, re.M):
            if tm.group(1) not in typenames:
                typenames.add(tm.group(1))
                typedefs.append(tm.group(0))
        for dm in re.finditer(r'^#define\b(?:[^\n]*\\\n)*[^\n]*$', pre, re.M):
            blk = dm.group(0)
            mn = re.match(r'^#define\s+(\w+)', blk)
            if not mn:
                continue
            mname = mn.group(1)
            if mname in existing_macros:
                if norm(blk) == existing_macros[mname]:
                    continue                      # identical, already present
                # Same macro name, different body. Rename this file's copy;
                # merging two different definitions is not a guess to make here.
                newname = "%s_%s" % (mname, f[5:])
                blk = re.sub(r'^#define\s+%s\b' % re.escape(mname),
                             '#define %s' % newname, blk)
                body = re.sub(r'\b%s\b' % re.escape(mname), newname, body)
                conflicts.append("%s: macro %s renamed to %s" % (f, mname, newname))
                mname = newname
            if blk not in src and blk not in macros:
                existing_macros[mname] = norm(blk)
                macros.append(blk)
        bodies[f] = body
        # Join declarations that span several lines before scanning. A 20-parameter
        # prototype wraps, and dropping it silently changes the caller's
        # outgoing-argument area -- which resizes the stack frame.
        joined, buf = [], ""
        for line in pre.splitlines():
            c = code_of(line)
            if buf:
                buf += " " + c
                if c.endswith(';'):
                    joined.append(buf); buf = ""
                continue
            if c.startswith('extern') and not c.endswith(';'):
                buf = c
                continue
            joined.append(c)
        if buf:
            joined.append(buf)

        for c in joined:
            if not (c.startswith('extern') and c.endswith(';')):
                continue
            mf = re.search(r'\b(func_[0-9A-F]+)\s*\(', c)
            if mf and (mf.group(1) in defined or mf.group(1) in funcs):
                continue
            n = decl_name(c)
            if n is None:
                continue
            if n in have:
                prior = have[n]
                if prior is not None and norm(prior) != norm(c):
                    conflicts.append("%s: %s declared as\n      have: %s\n      want: %s"
                                     % (f, n, prior, c))
                continue
            have[n] = c
            decls.append(c)

    end_of_types = 0
    for m in re.finditer(r'^\}\s*\w+;\s*(?:/\*[^\n]*\*/)?\s*$', src, re.M):
        end_of_types = m.end()
    if not end_of_types:
        m = re.search(r'^#include\s+"common\.h"\s*$', src, re.M)
        end_of_types = m.end() if m else 0

    block = ""
    # A typedef captured before a later rename still names the old type.
    # Renaming Holder -> Holder_X after Actor was captured leaves Actor
    # pointing at the ORIGINAL Holder, which compiles whenever the two
    # happen to share the fields being used and silently selects the wrong
    # layout when they do not.
    for _k, _t in enumerate(typedefs):
        for _old, _new in renames.items():
            _t = re.sub(r'(?<![\w.])%s\b' % re.escape(_old), _new, _t)
        typedefs[_k] = _t

    if typedefs:
        block += "\n\n" + "\n\n".join(typedefs)
    if macros:
        block += "\n\n" + "\n".join(macros)
    if decls:
        block += "\n\n" + "\n".join(decls)
    if block:
        src = src[:end_of_types] + block + "\n" + src[end_of_types:]

    for f in funcs:
        pat = '#pragma GLOBAL_ASM("asm/nonmatchings/%s/%s.s")' % (cluster, f)
        if pat not in src:
            raise SystemExit("error: no pragma for %s in %s" % (f, srcpath))
        src = src.replace(pat, bodies[f].rstrip())
        for frag in absorbed.get(f, []):
            fp = '#pragma GLOBAL_ASM("asm/nonmatchings/%s/%s.s")\n' % (cluster, frag)
            if fp not in src:
                raise SystemExit("error: no pragma for absorbed fragment %s" % frag)
            src = src.replace(fp, '')

    # A previous pass may have left an extern for a function this pass now
    # defines here; its hand-written signature can disagree with the definition.
    now_defined = set(re.findall(
        r'^[A-Za-z_][A-Za-z0-9_ \*]*?\b(func_[0-9A-F]+)\s*\([^;{]*\)\s*\{', src, re.M))
    kept = []
    for line in src.splitlines(True):
        t = code_of(line)
        if t.startswith('extern'):
            mf = re.search(r'\b(func_[0-9A-F]+)\s*\(', t)
            if mf and mf.group(1) in now_defined:
                continue
        kept.append(line)
    src = "".join(kept)

    # Functions defined in this file may be called before their definition.
    # Emit prototypes generated from the definitions themselves, so they can
    # never disagree with the real signature the way a hand-written one can.
    defs = {}
    for m in re.finditer(
            r'^([A-Za-z_][A-Za-z0-9_ \*]*?\b(func_[0-9A-F]+)\s*\([^;{]*\))\s*\{',
            src, re.M):
        defs[m.group(2)] = " ".join(m.group(1).split())

    src = re.sub(r'\n/\* Forward declarations[^\n]*\n(?: \*[^\n]*\n)*'
                 r'(?:[A-Za-z_][^\n]*\);\n)*', '\n', src)

    if defs:
        fwd = ("\n/* Forward declarations for functions defined in this file,\n"
               " * generated from the definitions so they cannot drift. */\n"
               + "\n".join("%s;" % defs[k] for k in sorted(defs)) + "\n")
        # Immediately before the first function definition: past every typedef
        # and extern, but ahead of any call site.
        first = None
        for m in re.finditer(
                r'^[A-Za-z_][A-Za-z0-9_ \*]*?\bfunc_[0-9A-F]+\s*\([^;{]*\)\s*\{',
                src, re.M):
            first = m.start()
            break
        if first is None:
            first = len(src)
        # keep any comment block immediately above that definition with it
        head = src[:first].rstrip()
        cm = re.search(r'(/\*(?:[^*]|\*(?!/))*\*/\s*)$', head)
        if cm:
            first = len(head) - len(cm.group(1))
        src = src[:first] + fwd + "\n" + src[first:]

    # Previous passes leave typedefs interleaved with declarations, so
    # "after the last typedef" can land below a declaration that uses one.
    # Normalise: every typedef moves above its first use.
    for _ in range(8):
        moved = False
        for m in list(re.finditer(
                r'^typedef\s+(?:struct|union|enum)\s*\w*\s*\{[^}]*\}\s*(\w+)\s*;\n',
                src, re.M)):
            name, text = m.group(1), m.group(0)
            use = re.search(r'^(?:extern|typedef)\s[^\n]*\b%s\b' % re.escape(name),
                            src, re.M)
            if use and use.start() < m.start():
                src = src[:m.start()] + src[m.end():]
                anchor = re.search(r'^(?:extern|typedef)\s[^\n]*\b%s\b' % re.escape(name),
                                   src, re.M).start()
                src = src[:anchor] + text + src[anchor:]
                moved = True
                break
        if not moved:
            break

    open(srcpath, 'w').write(src)
    if conflicts:
        print("CONFLICTS (resolved in favour of the existing declaration):")
        for c in conflicts:
            print("   " + c)
    print("integrated %d into %s (+%d decls, +%d macros, +%d typedefs); pragmas left: %d"
          % (len(funcs), srcpath, len(decls), len(macros), len(typedefs), src.count("GLOBAL_ASM")))


if __name__ == "__main__":
    main()
