"""linked_swap.py -- put the wired func_8016A058 into src/code_80165340.c.

usage: linked_swap.py <src.c> <func_8016A058.c> <types.h> <out.c> <pad.s>
                      <text_short_bytes> <rodata_short_bytes>

Writes <out.c>: <src.c> with the function's GLOBAL_ASM pragma replaced by the
wired C.  It edits NEITHER input; linked.sh copies <out.c> over the source for
the duration of one build and puts the original back.

Everything this script changes on the way in is a RECONCILIATION the landing
commit has to make for real.  Today there is exactly one, inlining types.h;
no identifier in the wired source collides with the host file's own (`Sub`
was renamed `Sub7530` in the workspace already), so RECONCILE is empty.  A
textual rewrite that becomes necessary goes in that list with its reason: the
script prints which entries fired and fails if one no longer applies, so the
list cannot rot silently.
"""
import re
import sys

PRAGMA = '#pragma GLOBAL_ASM("asm/nonmatchings/code_80165340/func_8016A058.s")'

# (description, where, pattern, replacement)
#   where = 'host'  : applied to src/code_80165340.c's own text
#           'body'  : applied to the wired function + types.h
RECONCILE = [
]


def main():
    src, body, types, out, pad, tshort, rshort = sys.argv[1:8]
    tshort, rshort = int(tshort), int(rshort)
    host = open(src).read()
    if PRAGMA not in host:
        raise SystemExit("linked_swap: pragma not found in %s -- already swapped?" % src)
    fn = open(body).read()
    ty = open(types).read()
    # types.h goes in inline: the build's include path is -Iinclude -I. -Isrc/,
    # none of which holds it, and on landing day these typedefs live in the .c.
    inc = '#include "types.h"'
    if fn.count(inc) != 1:
        raise SystemExit("linked_swap: expected exactly one %s in %s" % (inc, body))
    fn = fn.replace(inc, "/* ---- notes/func_8016A058/types.h ---- */\n" + ty +
                    "/* ---- end types.h ---- */\n")
    fired = []
    for desc, where, pat, rep in RECONCILE:
        if where == 'host':
            host, n = re.subn(pat, rep, host, flags=re.M)
        else:
            fn, n = re.subn(pat, rep, fn, flags=re.M)
        if n == 0:
            raise SystemExit("linked_swap: reconciliation no longer applies: " + desc)
        fired.append((n, where, desc))
    tail = ""
    if tshort > 0 or rshort > 0:
        # Not a landing device.  While the function is still short of the ROM's
        # length, everything behind it in .text (and behind its pool in
        # .rodata) would slide and the "anywhere else" comparison would be
        # noise.  The pad restores the two lengths and nothing else.
        with open(pad, "w") as f:
            if rshort > 0:
                f.write("    .section .rodata\n    .space %d\n" % rshort)
            f.write("    .text\n")
            if tshort > 0:
                f.write("    .space %d\n" % tshort)
        tail = '\n#pragma GLOBAL_ASM("%s")\n' % pad
    host = host.replace(PRAGMA, fn + tail, 1)
    open(out, "w").write(host)
    for n, where, desc in fired:
        print("  reconcile [%s x%d] %s" % (where, n, desc))


if __name__ == "__main__":
    main()
