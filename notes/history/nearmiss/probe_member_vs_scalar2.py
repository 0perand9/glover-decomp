#!/usr/bin/env python3
"""Second battery: pin down *why* a member declaration cannot give the ROM's
four-word head load, and probe the remaining exotic spellings."""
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
        return "CC1 FAIL " + r.stderr.strip()[:160]
    subprocess.call([sys.executable, W+"/tools/fixup_asm.py", s, y])
    return [l.rstrip() for l in open(y) if l.strip() and not l.lstrip().startswith((".", "#"))]

def show(name, src, flags="-O2 -G0", sym="D_8028D9C0"):
    out = build(src, flags)
    if isinstance(out, str):
        print("%-38s %s" % (name, out)); return
    ref = [k for k, l in enumerate(out) if sym in l]
    if not ref:
        print("%-38s NO SYMBOL REF" % name); return
    lo = ref[0]; hi = lo
    for k in range(lo, min(lo+12, len(out))):
        hi = k
        if re.search(r'\b(beql|beq|bnel|bne)\b', out[k]): break
    win = [w.strip() for w in out[lo:hi+1]]
    n = len(win) - 1  # words before the branch
    print("%-38s [%d] %s" % (name, n, " | ".join(win)))

HDR = '''#include "common.h"
typedef struct ObjB { struct ObjB *next; struct ObjB *prev; u8 pad08[0x6C]; } ObjB;
typedef struct ListB { ObjB head; s32 count; } ListB;
extern ListB D_8028D9C0;
extern s32 D_8028DA34;
extern void sink(ObjB *);
extern s32 gate;
'''

print("--- mechanism: split the two references across cse extended basic blocks")

# A: member load, then a call + join, then the &L compare.  Different EBB.
show("A member, &L after a call/join", HDR + '''
ObjB *probe(ObjB *p) {
    ObjB *q = D_8028D9C0.head.next;
    if (gate) { sink(p); }
    while (q != (ObjB *)&D_8028D9C0) {
        if (q->pad08[0] < p->pad08[0]) { break; }
        q = q->next;
    }
    p->next = q;
    return p;
}
''')

# B: same, but the join is a plain if/else with no call
show("B member, &L after an if/else join", HDR + '''
ObjB *probe(ObjB *p) {
    ObjB *q = D_8028D9C0.head.next;
    if (gate) { p->pad08[1] = 1; } else { p->pad08[2] = 2; }
    while (q != (ObjB *)&D_8028D9C0) {
        if (q->pad08[0] < p->pad08[0]) { break; }
        q = q->next;
    }
    p->next = q;
    return p;
}
''')

print()
print("--- remaining exotic spellings of the member form")

show("C integer-cast sentinel", HDR + '''
ObjB *probe(ObjB *p) {
    ObjB *q;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        while ((u32)q != (u32)&D_8028D9C0) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028DA34 = D_8028DA34 + 1;
    }
    return p;
}
''')

show("D static definition, not extern", '''#include "common.h"
typedef struct ObjB { struct ObjB *next; struct ObjB *prev; u8 pad08[0x6C]; } ObjB;
typedef struct ListB { ObjB head; s32 count; } ListB;
static ListB D_8028D9C0;
extern s32 D_8028DA34;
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
        D_8028DA34 = D_8028DA34 + 1;
    }
    return p;
}
''')

show("E do/while, test only at bottom", HDR + '''
ObjB *probe(ObjB *p) {
    ObjB *q;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        do {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        } while (q != (ObjB *)&D_8028D9C0);
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028DA34 = D_8028DA34 + 1;
    }
    return p;
}
''')

show("F sentinel as ListB*, compare casts q", HDR + '''
ObjB *probe(ObjB *p) {
    ObjB *q;
    if (p->next == NULL) {
        q = D_8028D9C0.head.next;
        while ((ListB *)q != &D_8028D9C0) {
            if (q == NULL) { sink(q); }
            if (q->pad08[0] < p->pad08[0]) { break; }
            q = q->next;
        }
        p->next = q; p->prev = q->prev; q->prev->next = p; q->prev = p;
        D_8028DA34 = D_8028DA34 + 1;
    }
    return p;
}
''')

show("G member load twice (guide's 2-ref row)", HDR + '''
ObjB *probe(ObjB *p) {
    p->next = D_8028D9C0.head.next;
    p->prev = D_8028D9C0.head.next;
    return p;
}
''')

show("H member load once, no &L (guide's 1-ref row)", HDR + '''
ObjB *probe(ObjB *p) {
    p->next = D_8028D9C0.head.next;
    return p;
}
''')

show("I bare scalar twice (guide's scalar row)", '''#include "common.h"
typedef struct ObjB { struct ObjB *next; struct ObjB *prev; u8 pad08[0x6C]; } ObjB;
extern ObjB *D_8028D9C0;
ObjB *probe(ObjB *p) {
    p->next = D_8028D9C0;
    p->prev = D_8028D9C0;
    return p;
}
''')
