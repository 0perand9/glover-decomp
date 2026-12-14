#!/usr/bin/env python3
"""Micro-test: when does reorg leave a conditional branch's delay slot for the
EAGER fill (copy the taken arm's insn into the slot, drop the `j`) instead of
taking the preceding insn with the simple backward scan?

Target shape (ROM, func_8014E9F4 @ 0x8014EAE0):
    sb   $v0,0x8D($s1)
    bnez $a1,L
     li  $v0,21
    li   $v0,7
  L: sb  $v0,0x8D($s1)
5 insns.  The simple-scan outcome is 6 (bnez / sb in slot / j / li7 / li21 / sb).
"""
import os, re, subprocess, tempfile, sys

# repo root: two levels up from notes/history/nearmiss/
import os.path
W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

HDR = """#include "common.h"
typedef struct S {
    u8 pad[0x80];
    s16 a;
    s16 b;
    u8  c;
    u8  d;
    s32 e;
    s32 *f;
} S;
extern S *gp;
extern s32 gv;
extern void sink(void);
"""

def build(src, flags="-O2 -G0"):
    d = tempfile.mkdtemp()
    cf = os.path.join(d, "v.c"); open(cf, "w").write(src)
    i = os.path.join(d, "v.i"); s = os.path.join(d, "v.s"); y = os.path.join(d, "y.s")
    if subprocess.call(["cpp", "-nostdinc", "-I"+W+"/include", "-I"+W, cf, "-o", i]) != 0:
        return "CPP FAIL"
    r = subprocess.run([W+"/tools/sn272/cc1-sn0001", i, "-o", s, "-quiet"]+flags.split(),
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(s):
        return "CC1 FAIL " + (r.stderr or "").strip()[:140]
    subprocess.call([sys.executable, W+"/tools/fixup_asm.py", s, y])
    return [l.strip() for l in open(y) if l.strip() and not l.lstrip().startswith((".", "#"))]

CASES = {}

CASES["A store immediately before"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    p->d = 5;
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["B load immediately before"] = """
void probe(S *p, s32 k) {
    p->d = 5;
    p->e = p->a;
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["C call immediately before"] = """
void probe(S *p, s32 k) {
    p->d = 5;
    sink();
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["D nothing before (arg only)"] = """
void probe(S *p, s32 k) {
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["E label before (loop head)"] = """
void probe(S *p, s32 k) {
    s32 i;
    for (i = 0; i < 4; i++) {
        if (k == 0) { p->d = 7; } else { p->d = 21; }
        p++;
    }
    p->f = &gv;
}
"""

CASES["F store before, no code after the if"] = """
void probe(S *p, s32 k) {
    p->d = 5;
    if (k == 0) { p->d = 7; } else { p->d = 21; }
}
"""

CASES["G store before, ternary"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    p->d = 5;
    p->d = (k == 0) ? 7 : 21;
    p->f = &gv;
}
"""

CASES["H arms store to DIFFERENT fields"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    p->d = 5;
    if (k == 0) { p->c = 7; } else { p->c = 21; }
    p->f = &gv;
}
"""

CASES["I arms assign a local, one store after"] = """
void probe(S *p, s32 k) {
    s32 t;
    p->b = 0;
    p->d = 5;
    if (k == 0) { t = 7; } else { t = 21; }
    p->d = t;
    p->f = &gv;
}
"""

CASES["J branch on a struct field, not a param"] = """
void probe(S *p) {
    p->b = 0;
    p->d = 5;
    if (p->e == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["K preceding insn sets the tested value"] = """
void probe(S *p, s32 k) {
    p->d = 5;
    k = k + 1;
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

for name in sorted(CASES):
    out = build(HDR + CASES[name])
    if isinstance(out, str):
        print("%-40s %s" % (name, out)); continue
    # find the bnez/beq and print a window
    k = None
    for j, l in enumerate(out):
        if re.match(r'(bne|beq|bnez|beqz)\b', l) and j > 0:
            k = j; break
    if k is None:
        print("%-40s NO BRANCH: %s" % (name, " | ".join(out[:8]))); continue
    win = out[max(0, k-2):k+6]
    eager = any(l.startswith("j\t") or l.startswith("j ") for l in out[k:k+4])
    print("%-40s %-6s %s" % (name, "simple" if eager else "EAGER", " | ".join(win)))
