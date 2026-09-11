#!/usr/bin/env python3
"""
Move already-decompiled functions between cluster source files.

Splitting a cluster at a translation-unit seam means the new file starts life as
all GLOBAL_ASM pragmas, even for functions already written in C in the old file.
This transplants those definitions -- with the declarations, typedefs and macros
they need -- so the split is mechanical rather than hand surgery.

    tools/redistribute.py <from-cluster> <to-cluster>

Every function the destination lists as a pragma and the source defines in C is
moved. Anything the destination does not ask for is left alone.
"""
import re
import sys


def code_of(line):
    return re.sub(r'/\*.*?\*/\s*$', '', line).strip()


def decl_name(text):
    m = re.search(r'\b([A-Za-z_]\w*)\s*\(', text)
    if m:
        return m.group(1)
    m = re.search(r'\b([A-Za-z_]\w*)\s*(?:\[[^\]]*\])?\s*;\s*$', text)
    return m.group(1) if m else None


def extract_function(src, name):
    """Return (body, remaining_src) for a brace-balanced function definition."""
    m = re.search(r'^[A-Za-z_][A-Za-z0-9_ \*]*?\b%s\s*\([^;{]*\)\s*\{' % re.escape(name),
                  src, re.M)
    if not m:
        return None, src
    # keep a doc comment sitting immediately above the definition
    start = m.start()
    head = src[:start].rstrip()
    cm = re.search(r'(/\*(?:[^*]|\*(?!/))*\*/\s*)$', head)
    if cm:
        start = len(head) - len(cm.group(1))
    i = src.index('{', m.start())
    depth = 0
    while i < len(src):
        if src[i] == '{':
            depth += 1
        elif src[i] == '}':
            depth -= 1
            if depth == 0:
                i += 1
                break
        i += 1
    return src[start:i] + "\n", src[:start] + src[i:]


def main():
    if len(sys.argv) != 3:
        raise SystemExit(__doc__)
    src_cl, dst_cl = sys.argv[1], sys.argv[2]
    src_path, dst_path = "src/%s.c" % src_cl, "src/%s.c" % dst_cl
    src = open(src_path).read()
    dst = open(dst_path).read()

    wanted = re.findall(r'nonmatchings/%s/(func_[0-9A-F]+)\.s' % dst_cl, dst)
    defined = set(re.findall(
        r'^[A-Za-z_][A-Za-z0-9_ \*]*?\b(func_[0-9A-F]+)\s*\([^;{]*\)\s*\{', src, re.M))
    to_move = [f for f in wanted if f in defined]
    if not to_move:
        print("nothing to move")
        return

    # carry the types and macros the destination does not already have
    dst_types = set(re.findall(r'\}\s*(\w+)\s*;', dst))
    dst_macros = set(re.findall(r'^#define\s+(\w+)', dst, re.M))
    carried = []
    for m in re.finditer(
            r'^typedef\s+(?:struct|union|enum)\s*\w*\s*\{[^}]*\}\s*(\w+)\s*;', src, re.M):
        if m.group(1) not in dst_types:
            dst_types.add(m.group(1))
            carried.append(m.group(0))
    for m in re.finditer(r'^#define\b(?:[^\n]*\\\n)*[^\n]*$', src, re.M):
        mn = re.match(r'^#define\s+(\w+)', m.group(0))
        if mn and mn.group(1) not in dst_macros:
            dst_macros.add(mn.group(1))
            carried.append(m.group(0))

    have = {decl_name(code_of(l)) for l in dst.splitlines()
            if code_of(l).startswith('extern')} - {None}
    decls = []
    for line in src.splitlines():
        c = code_of(line)
        if not (c.startswith('extern') and c.endswith(';')):
            continue
        n = decl_name(c)
        if n and n not in have:
            have.add(n)
            decls.append(c)

    bodies = []
    for f in to_move:
        body, src = extract_function(src, f)
        if body:
            bodies.append((f, body))

    block = ""
    if carried:
        block += "\n\n" + "\n\n".join(carried)
    if decls:
        block += "\n\n" + "\n".join(decls)
    if block:
        anchor = 0
        for m in re.finditer(r'\}\s*\w+;\s*$', dst, re.M):
            anchor = m.end()
        if not anchor:
            m = re.search(r'^#include\s+"common\.h"\s*$', dst, re.M)
            anchor = m.end() if m else 0
        dst = dst[:anchor] + block + "\n" + dst[anchor:]

    for f, body in bodies:
        pat = '#pragma GLOBAL_ASM("asm/nonmatchings/%s/%s.s")' % (dst_cl, f)
        dst = dst.replace(pat, body.rstrip())

    open(src_path, 'w').write(src)
    open(dst_path, 'w').write(dst)
    print("moved %d function(s) %s -> %s (+%d decls, +%d types/macros)"
          % (len(bodies), src_cl, dst_cl, len(decls), len(carried)))
    print("  %s" % " ".join(f for f, _ in bodies))


if __name__ == "__main__":
    main()
