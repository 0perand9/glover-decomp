#!/usr/bin/env python3
"""
Let one .c file mix decompiled C with not-yet-decompiled assembly.

Functions that are not decompiled yet stay in the .c as

    #pragma GLOBAL_ASM("asm/nonmatchings/<file>/<func>.s")

Two phases:

  strip  <in.c> <out.c>     blank out the pragmas so cc1 never sees them
                            (line numbers are preserved so diagnostics stay useful)
  merge  <in.c> <cc1.s> <out.s>
                            splice each pragma's asm file back in at the position
                            it occupied in the source

Order matters: functions must land in the ROM in their original order, so units
are emitted by their line number in the .c, interleaving compiled and included
code exactly as written.
"""
import os
import re
import sys

PRAGMA = re.compile(r'^\s*#pragma\s+GLOBAL_ASM\s*\(\s*"([^"]+)"\s*\)\s*$')


def strip(src, dst):
    n = 0
    with open(src) as f, open(dst, "w") as o:
        for line in f:
            if PRAGMA.match(line):
                o.write("\n")   # keep line numbering intact
                n += 1
            else:
                o.write(line)
    return n


def split_functions(spath):
    """Split cc1 output into (preamble, [(name, body)...], trailer)."""
    lines = open(spath).read().splitlines(keepends=True)
    funcs = []
    preamble = []
    i = 0
    cur_name = None
    cur = []
    seen_first = False
    trailer = []
    while i < len(lines):
        ln = lines[i]
        m = re.match(r'\s*\.ent\s+(\S+)', ln)
        if m:
            cur_name = m.group(1)
            seen_first = True
            # cc1 emits a function's literal pool -- its string constants, and
            # the jump table of any switch -- in a .rdata chunk just *ahead* of
            # the .ent, between it and the previous function's .end. Those
            # bytes belong to the function that follows, so they travel with
            # it. While a file is all C the distinction is invisible, because
            # the units are written out back to back either way; it starts to
            # matter the moment a GLOBAL_ASM pragma sits between two C
            # functions, because then the pool has to land on the correct side
            # of the pragma's own rodata.
            cur = trailer + [ln]
            trailer = []
            i += 1
            while i < len(lines):
                cur.append(lines[i])
                if re.match(r'\s*\.end\s+' + re.escape(cur_name), lines[i]):
                    break
                i += 1
            i += 1
            funcs.append((cur_name, "".join(cur)))
            cur_name = None
            continue
        if not seen_first:
            preamble.append(ln)
        else:
            trailer.append(ln)
        i += 1
    # cc1 emits a file's literal pool ahead of the first function, but that pool
    # belongs to that function, not to the top of the file. Everything before
    # the first .ent is emitted before every unit, so leaving it there would
    # push the pool in front of any GLOBAL_ASM included above the function and
    # reverse the two in the output section. Hand the data half back to the
    # first function so source order survives.
    if funcs:
        for k, ln in enumerate(preamble):
            if re.match(r'\s*\.(rdata|rodata|data|sdata)\s*$', ln):
                name, body = funcs[0]
                funcs[0] = (name, "".join(preamble[k:]) + body)
                preamble = preamble[:k]
                break
    return "".join(preamble), funcs, "".join(trailer)


def source_units(cpath, compiled_names):
    """Ordered list of (line_no, kind, value) for the .c file."""
    units = []
    lines = open(cpath).read().splitlines()
    for idx, line in enumerate(lines):
        m = PRAGMA.match(line)
        if m:
            units.append((idx, "asm", m.group(1)))
    for name in compiled_names:
        # A definition is a top-level declarator: it starts in column 0 with a
        # return type. Matching a bare "name(" anywhere instead treats a CALL as
        # the definition -- "if (func_X(a) == 0) {" passes both the not-a-
        # prototype and not-an-extern tests -- and the function then gets
        # emitted at the caller's position instead of its own. That silently
        # moved one function 0xE9C bytes early.
        pat = re.compile(r'^[A-Za-z_][A-Za-z0-9_ \*]*\b' + re.escape(name) + r'\s*\(')
        found = None
        for idx, line in enumerate(lines):
            if not pat.match(line):
                continue
            if line.rstrip().endswith(";"):
                continue          # prototype
            if line.startswith(("extern", "static extern")):
                continue
            found = idx
            break
        units.append((found if found is not None else 10 ** 9, "c", name))
    units.sort(key=lambda u: u[0])
    return units


def merge(cpath, spath, out):
    preamble, funcs, trailer = split_functions(spath)
    bodies = dict(funcs)
    units = source_units(cpath, [n for n, _ in funcs])

    with open(out, "w") as o:
        o.write('.include "macro.inc"\n')
        o.write(preamble)
        for _, kind, val in units:
            if kind == "c":
                o.write(bodies[val])
            else:
                if not os.path.exists(val):
                    raise SystemExit(f"error: {cpath}: missing asm file {val}")
                o.write("\n/* GLOBAL_ASM %s */\n" % val)
                o.write("    .set noreorder\n    .set noat\n")
                # splat marks jump tables .late_rodata, an IDO concept: that
                # compiler emitted them after the rest of .rodata. GCC has no
                # such section, our linker script never names it, and ld would
                # drop the table into an orphan section away from the data it
                # belongs with. It is ordinary read-only data here.
                o.write(re.sub(r'^\s*\.section\s+\.late_rodata\s*$', '    .rdata',
                               open(val).read(), flags=re.M))
                # An .s holding only data leaves the assembler in .rodata, and
                # nothing puts it back: the next C function then assembles into
                # the middle of the rodata block, and its .end cannot even size
                # it because the label and the end of the body are in different
                # sections. Restore .text after every include. For a function's
                # .s, which already ends there, this is a no-op.
                o.write("\n    .set at\n    .set reorder\n    .text\n")
        o.write(trailer)


def main():
    if len(sys.argv) < 2:
        raise SystemExit(__doc__)
    cmd = sys.argv[1]
    if cmd == "strip":
        n = strip(sys.argv[2], sys.argv[3])
        return 0
    if cmd == "merge":
        merge(sys.argv[2], sys.argv[3], sys.argv[4])
        return 0
    raise SystemExit(f"unknown command {cmd!r}")


if __name__ == "__main__":
    sys.exit(main())
