#!/usr/bin/env python3
"""Generate member-spelling variants of the func_8014E9F4 tail and report the
head-load shape for each.  Target (ROM): FOUR words
    lui  $s0,%hi(L) ; lw $s0,%lo(L)($s0) ; lui $v0,%hi(L) ; addiu $v0,$v0,%lo(L)
Member declarations are believed to give THREE (la + lw 0(reg))."""
import os, subprocess, sys, tempfile, re

# repo root: two levels up from notes/history/nearmiss/
import os.path
W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))

HDR = r'''
#include "common.h"
typedef struct ObjB {
    struct ObjB *next;
    struct ObjB *prev;
    u8 pad08[0x6C];
} ObjB;
extern void sink(ObjB *);
'''

# body template: {decl} {init} {sent} {cnt}
BODY = r'''
ObjB *probe(ObjB *p) {{
    ObjB *q;
    if (p->next == NULL) {{
        {pre}
        q = {init};
        while (q != {sent}) {{
            if (q == NULL) {{ sink(q); }}
            if (q->pad08[0] < p->pad08[0]) {{ break; }}
            q = q->next;
        }}
        p->next = q;
        p->prev = q->prev;
        q->prev->next = p;
        q->prev = p;
        {cnt} = {cnt} + 1;
    }}
    return p;
}}
'''

V = []
def add(name, decl, init, sent, cnt, pre="", flags="-O2 -G0"):
    V.append((name, HDR + decl + BODY.format(init=init, sent=sent, cnt=cnt, pre=pre), flags))

LISTB = "typedef struct ListB { ObjB head; s32 count; } ListB;\nextern ListB D_8028D9C0;\n"

# --- 0. control: the bare-scalar declaration the audit says matches the ROM
add("00 scalar control",
    "extern ObjB *D_8028D9C0;\nextern s32 D_8028DA34;\n",
    "D_8028D9C0", "(ObjB *)&D_8028D9C0", "D_8028DA34")

# --- 1. plain nested member (audit's baseline)
add("01 member .head.next", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count")

# --- 2. flat member at offset 0 (no nested struct)
add("02 flat member .next",
    "typedef struct ListF { ObjB *next; ObjB *prev; u8 pad[0x6C]; s32 count; } ListF;\n"
    "extern ListF D_8028D9C0;\n",
    "D_8028D9C0.next", "(ObjB *)&D_8028D9C0", "D_8028D9C0.count")

# --- 3. sentinel spelled &...head  (ADDR_EXPR of COMPONENT_REF at offset 0)
add("03 sentinel &L.head", LISTB, "D_8028D9C0.head.next",
    "&D_8028D9C0.head", "D_8028D9C0.count")

# --- 4. member via pointer held in a local
add("04 ptr in local", LISTB, "L->head.next", "(ObjB *)L", "L->count",
    pre="ListB *L = &D_8028D9C0;")

# --- 5. member via pointer local, sentinel off the symbol
add("05 ptr local + sym sentinel", LISTB, "L->head.next",
    "(ObjB *)&D_8028D9C0", "L->count", pre="ListB *L = &D_8028D9C0;")

# --- 6. struct is an array element (extern T x[1])
add("06 array-of-1 element",
    "typedef struct ListB { ObjB head; s32 count; } ListB;\nextern ListB D_8028D9C0[1];\n",
    "D_8028D9C0[0].head.next", "(ObjB *)D_8028D9C0", "D_8028D9C0[0].count")

# --- 7. array element, sentinel via &x[0]
add("07 array-of-1 &x[0]",
    "typedef struct ListB { ObjB head; s32 count; } ListB;\nextern ListB D_8028D9C0[1];\n",
    "D_8028D9C0[0].head.next", "(ObjB *)&D_8028D9C0[0]", "D_8028D9C0[0].count")

# --- 8. array of many, constant index 0
add("08 array-of-N index 0",
    "typedef struct ListB { ObjB head; s32 count; } ListB;\nextern ListB D_8028D9C0[4];\n",
    "D_8028D9C0[0].head.next", "(ObjB *)D_8028D9C0", "D_8028D9C0[0].count")

# --- 9. deeper nesting
add("09 deep nesting",
    "typedef struct Inner { ObjB h; } Inner;\n"
    "typedef struct Mid { Inner i; } Mid;\n"
    "typedef struct ListD { Mid m; s32 count; } ListD;\n"
    "extern ListD D_8028D9C0;\n",
    "D_8028D9C0.m.i.h.next", "(ObjB *)&D_8028D9C0", "D_8028D9C0.count")

# --- 10. union member at offset 0
add("10 union member",
    "typedef union U { ObjB head; struct { ObjB *n; ObjB *p; } l; } U;\n"
    "typedef struct ListU { U u; s32 count; } ListU;\n"
    "extern ListU D_8028D9C0;\n",
    "D_8028D9C0.u.head.next", "(ObjB *)&D_8028D9C0", "D_8028D9C0.count")

# --- 11. union: load through one arm, sentinel through the other
add("11 union two arms",
    "typedef union U { ObjB head; struct { ObjB *n; ObjB *p; } l; } U;\n"
    "typedef struct ListU { U u; s32 count; } ListU;\n"
    "extern ListU D_8028D9C0;\n",
    "D_8028D9C0.u.l.n", "(ObjB *)&D_8028D9C0.u.head", "D_8028D9C0.count")

# --- 12. different-typed lvalue at the same offset: cast-deref of &struct
add("12 cast-deref of &struct", LISTB, "*(ObjB **)&D_8028D9C0",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count")

# --- 13. member load, sentinel referenced FIRST (order swap)
add("13 sentinel materialised first", LISTB, "D_8028D9C0.head.next",
    "s", "D_8028D9C0.count", pre="ObjB *s = (ObjB *)&D_8028D9C0;")

# --- 14. struct member, count as a separate bare scalar
add("14 member head + scalar count",
    "typedef struct ListB { ObjB head; } ListB;\n"
    "extern ListB D_8028D9C0;\nextern s32 D_8028DA34;\n",
    "D_8028D9C0.head.next", "(ObjB *)&D_8028D9C0", "D_8028DA34")

# --- 15. self-referential head: the sentinel read out of the struct itself
add("15 member, no &L at all", LISTB, "D_8028D9C0.head.next",
    "D_8028D9C0.head.prev", "D_8028D9C0.count")

# --- 16..18  -G variants on the plain member spelling
for g in ("-G4", "-G8", "-G16"):
    add("16 member " + g, LISTB, "D_8028D9C0.head.next",
        "(ObjB *)&D_8028D9C0", "D_8028D9C0.count", flags="-O2 " + g)

# --- 19. bitfield-ish: member reached through a one-field wrapper at offset 0
add("19 wrapper at offset 0",
    "typedef struct Wrap { ObjB *next; } Wrap;\n"
    "typedef struct ListW { Wrap w; ObjB *prev; u8 pad[0x6C]; s32 count; } ListW;\n"
    "extern ListW D_8028D9C0;\n",
    "D_8028D9C0.w.next", "(ObjB *)&D_8028D9C0", "D_8028D9C0.count")

# --- 20. const struct (RTX_UNCHANGING_P on the member load)
add("20 const member",
    "typedef struct ListB { ObjB head; s32 count; } ListB;\n"
    "extern ListB D_8028D9C0;\nextern s32 D_8028DA34;\n",
    "D_8028D9C0.head.next", "(ObjB *)&D_8028D9C0", "D_8028DA34")

# --- 21. member, sentinel used twice (loop bottom too) but via a second local
add("21 member, two locals for &L", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count",
    pre="ObjB *unusedsink;")

# --- 22. array of ObjB: head is D_8028D9C0[0], sentinel is the array base
add("22 ObjB array head",
    "extern ObjB D_8028D9C0[];\nextern s32 D_8028DA34;\n",
    "D_8028D9C0[0].next", "(ObjB *)D_8028D9C0", "D_8028DA34")

# --- 23. no-cse-follow-jumps on the member spelling
add("23 member -fno-cse-follow-jumps", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count",
    flags="-O2 -G0 -fno-cse-follow-jumps")

# --- 24. member spelling at -O1
add("24 member -O1", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count", flags="-O1 -G0")

# --- 25. member spelling at -O3
add("25 member -O3", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count", flags="-O3 -G0")

# --- 26. -fforce-addr
add("26 member -fforce-addr", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count", flags="-O2 -G0 -fforce-addr")

# --- 27. -fno-force-mem
add("27 member -fno-force-mem", LISTB, "D_8028D9C0.head.next",
    "(ObjB *)&D_8028D9C0", "D_8028D9C0.count", flags="-O2 -G0 -fno-force-mem")

# --- 28. member, struct nested inside another static struct (offset 0)
add("28 outer struct offset 0",
    "typedef struct ListB { ObjB head; s32 count; } ListB;\n"
    "typedef struct Outer { ListB l; s32 x; } Outer;\n"
    "extern Outer D_8028D9C0;\n",
    "D_8028D9C0.l.head.next", "(ObjB *)&D_8028D9C0", "D_8028D9C0.l.count")


def build(src, flags):
    d = tempfile.mkdtemp()
    cf = os.path.join(d, "v.c")
    open(cf, "w").write(src)
    i = os.path.join(d, "v.i"); s = os.path.join(d, "v.s"); y = os.path.join(d, "y.s")
    if subprocess.call(["cpp", "-nostdinc", "-I" + W + "/include", "-I" + W, cf, "-o", i]) != 0:
        return "CPP FAIL"
    r = subprocess.run([W + "/tools/sn272/cc1-sn0001", i, "-o", s, "-quiet"] + flags.split(),
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(s):
        return "CC1 FAIL: " + r.stderr.strip()[:200]
    subprocess.call([sys.executable, W + "/tools/fixup_asm.py", s, y])
    out = [l.rstrip() for l in open(y) if l.strip() and not l.lstrip().startswith((".", "#"))]
    return out


TARGET = ["lui", "lw", "lui", "addiu"]

for name, src, flags in V:
    out = build(src, flags)
    if isinstance(out, str):
        print("%-34s  %s" % (name, out)); continue
    # isolate the head-load window: from first mention of the symbol up to the
    # branch that consumes it
    idx = [k for k, l in enumerate(out) if "D_8028D9C0" in l]
    if not idx:
        print("%-34s  NO SYMBOL REF" % name); continue
    lo = idx[0]
    hi = lo
    for k in range(lo, min(lo + 10, len(out))):
        hi = k
        if re.search(r'\b(beql|beq|bnel|bne)\b', out[k]):
            break
    win = out[lo:hi + 1]
    ops = [w.split()[0] for w in win]
    four = ops[:4] == TARGET
    print("%-34s  %-14s %s%s" % (name, flags, " | ".join(w.strip() for w in win),
                                 "   <<< FOUR-WORD" if four else ""))
