#!/usr/bin/env python3
"""Second reorg micro-test: confirm exactly what blocks fill_simple's backward
scan, so the negative result on func_8014E9F4's 0x8014EAE0 slot is principled."""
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
extern u8 gb;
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

CASES["L label before the branch (goto)"] = """
void probe(S *p, s32 k) {
    if (k == 3) { goto again; }
    p->b = 0;
    p->d = 5;
again:
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["M two-insn compare before"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    p->d = 5;
    if (k == 3) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["N store to a GLOBAL byte before"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    gb = 5;
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["O arms are function calls"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    p->d = 5;
    if (k == 0) { sink(); } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["P arms set the SAME reg, store after (ROM shape)"] = """
void probe(S *p, s32 k) {
    p->b = 0;
    p->d = 5;
    p->d = (k == 0) ? 7 : 21;
    p->f = &gv;
}
"""

CASES["Q store into the delay slot of a prior branch"] = """
void probe(S *p, s32 k, s32 m) {
    p->b = 0;
    if (m != 0) {
        p->d = 5;
    }
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

CASES["R preceding store uses a DIFFERENT value reg"] = """
void probe(S *p, s32 k, s32 v) {
    p->b = 0;
    p->d = v;
    if (k == 0) { p->d = 7; } else { p->d = 21; }
    p->f = &gv;
}
"""

for name in sorted(CASES):
    out = build(HDR + CASES[name])
    if isinstance(out, str):
        print("%-46s %s" % (name, out)); continue
    ks = [j for j, l in enumerate(out) if re.match(r'(bne|beq)\b', l)]
    if not ks:
        print("%-46s NO BRANCH" % name); continue
    k = ks[-1] if len(ks) > 1 else ks[0]
    # pick the branch whose next-but-two is a li 21 or a j
    for kk in ks:
        if any("0x00000015" in l for l in out[kk:kk+5]):
            k = kk; break
    win = out[max(0, k-2):k+6]
    eager = not any(l.startswith("j\t$L") for l in out[k:k+4])
    print("%-46s %-6s %s" % (name, "EAGER" if eager else "simple", " | ".join(win)))
