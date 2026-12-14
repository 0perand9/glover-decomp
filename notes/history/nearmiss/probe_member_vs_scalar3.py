#!/usr/bin/env python3
"""Third battery: full flag sweep on the plain member spelling, plus the
remaining source shapes.  Prints the whole D_8028D9C0 neighbourhood so the
4-word vs 3-word head load is unambiguous."""
import os, subprocess, tempfile, re, sys

# repo root: two levels up from notes/history/nearmiss/
import os.path
W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

def build(src, flags="-O2 -G0"):
    d = tempfile.mkdtemp()
    cf = os.path.join(d, "v.c"); open(cf, "w").write(src)
    i = os.path.join(d, "v.i"); s = os.path.join(d, "v.s"); y = os.path.join(d, "y.s")
    if subprocess.call(["cpp", "-nostdinc", "-I"+W+"/include", "-I"+W, cf, "-o", i]) != 0:
        return "CPP FAIL"
    r = subprocess.run([W+"/tools/sn272/cc1-sn0001", i, "-o", s, "-quiet"]+flags.split(),
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(s):
        return "CC1 FAIL " + (r.stderr or "").strip()[:160]
    subprocess.call([sys.executable, W+"/tools/fixup_asm.py", s, y])
    return [l.rstrip() for l in open(y) if l.strip() and not l.lstrip().startswith((".", "#"))]

def classify(out):
    """Return the head-load shape: the instructions from the first symbol
    reference through the insn that consumes it."""
    ref = [k for k, l in enumerate(out) if "D_8028D9C0" in l and "+116" not in l]
    if not ref: return "NO REF", ""
    lo = ref[0]; hi = lo
    for k in range(lo, min(lo+8, len(out))):
        hi = k
        if re.search(r'\b(beql|beq|bnel|bne)\b', out[k]): break
    win = [w.strip() for w in out[lo:hi+1]]
    ops = [w.split()[0] for w in win]
    shape = "4-WORD ROM" if ops[:2] == ["lui", "lw"] else "3-word la"
    return shape, " | ".join(win)

WHILE = '''#include "common.h"
typedef struct ObjB { struct ObjB *next; struct ObjB *prev; u8 pad08[0x6C]; } ObjB;
typedef struct ListB { ObjB head; s32 count; } ListB;
extern ListB D_8028D9C0;
extern void sink(ObjB *);
ObjB *probe(ObjB *p) {
    ObjB *q;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        while (q != (ObjB *)&D_8028D9C0) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    return p;
}
'''

FLAGS = [
    "-O2 -G0",
    "-O2 -G0 -fno-rerun-cse-after-loop",
    "-O2 -G0 -fno-cse-follow-jumps",
    "-O2 -G0 -fno-cse-skip-blocks",
    "-O2 -G0 -fno-expensive-optimizations",
    "-O2 -G0 -fno-strength-reduce",
    "-O2 -G0 -fno-thread-jumps",
    "-O2 -G0 -fno-schedule-insns",
    "-O2 -G0 -fno-schedule-insns2",
    "-O2 -G0 -fno-peephole",
    "-O2 -G0 -fno-delayed-branch",
    "-O2 -G0 -fno-function-cse",
    "-O2 -G0 -fno-defer-pop",
    "-O2 -G0 -fomit-frame-pointer",
    "-O2 -G0 -fno-inline",
    "-O2 -G0 -funroll-loops",
    "-O2 -G0 -fno-caller-saves",
    "-O2 -G0 -fpeephole -fforce-addr",
    "-O2 -G0 -fno-move-all-movables",
    "-O2 -G0 -fno-reduce-all-givs",
]
print("=== flag sweep, plain member spelling (while loop, the ROM's structure)")
for f in FLAGS:
    out = build(WHILE, f)
    if isinstance(out, str):
        print("  %-44s %s" % (f, out)); continue
    shape, win = classify(out)
    print("  %-44s %-11s %s" % (f, shape, win))

print()
print("=== remaining source shapes, -O2 -G0")

SHAPES = {}

SHAPES["for(;;) + break at top"] = '''
    ObjB *q;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        for (;;) {
            if (q == (ObjB *)&D_8028D9C0) { break; }
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    return p;
'''
SHAPES["for(q=..;q!=&L;q=q->next)"] = '''
    ObjB *q;
    if (p->next == NULL) {
        for (q = D_8028D9C0.head.next; q != (ObjB *)&D_8028D9C0; q = q->next) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    return p;
'''
SHAPES["register local for &L"] = '''
    ObjB *q;
    register ObjB *sent;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        sent = (ObjB *)&D_8028D9C0;
        while (q != sent) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    return p;
'''
SHAPES["&L seeded before the if"] = '''
    ObjB *q;
    ObjB *sent = (ObjB *)&D_8028D9C0;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        while (q != sent) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    return p;
'''
SHAPES["load in outer block, loop in inner"] = '''
    ObjB *q = D_8028D9C0.head.next;
    if (p->next == NULL) {
        while (q != (ObjB *)&D_8028D9C0) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028D9C0.count = D_8028D9C0.count + 1;
    }
    return p;
'''
SHAPES["count++ before the loop (seeds table)"] = '''
    ObjB *q;
    if (p->next == NULL) {
        D_8028D9C0.count = D_8028D9C0.count + 1;
        q = D_8028D9C0.head.next;
        while (q != (ObjB *)&D_8028D9C0) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
    }
    return p;
'''
HDR = '''#include "common.h"
typedef struct ObjB { struct ObjB *next; struct ObjB *prev; u8 pad08[0x6C]; } ObjB;
typedef struct ListB { ObjB head; s32 count; } ListB;
extern ListB D_8028D9C0;
extern void sink(ObjB *);
ObjB *probe(ObjB *p) {
'''
for name, body in SHAPES.items():
    out = build(HDR + body + "}\n")
    if isinstance(out, str):
        print("  %-38s %s" % (name, out)); continue
    shape, win = classify(out)
    print("  %-38s %-11s %s" % (name, shape, win))
