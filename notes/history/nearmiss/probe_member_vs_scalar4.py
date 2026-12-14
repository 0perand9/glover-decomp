#!/usr/bin/env python3
"""Fourth battery: the declaration of the list counter D_8028DA34.

Continues probe_member_vs_scalar{,2,3}.py.  Locates the repo from its own path,
so it runs from anywhere.

THE QUESTION.  The ROM spells the *same* counter two different ways:

  func_8014AAB8 @0x8014AAF4 (standalone)     func_8014ED9C @0x8014F208 (inlined)
      lui   $v1,%hi(C)     <- address            sw    $zero,0x0($s1)
      addiu $v1,$v1,%lo(C)    hoisted above      lui   $v0,%hi(C)
      sw    $zero,0x0($s0)    the store          lw    $v0,%lo(C)($v0)
      lw    $v0,0x0($v1)                         addiu $v0,$v0,-0x1
      addiu $v0,$v0,-0x1                         lui   $at,%hi(C)
      sw    $v0,0x0($v1)                         sw    $v0,%lo(C)($at)

The left column is a struct member: expand_expr force-regs a COMPONENT_REF's
constant address, cse shares the one pseudo between the load and the store, so
combine cannot fold it back and the address stays in a register.  The right
column is symbolic on BOTH ends *and* stays below the link stores -- and those
two properties are contradictory for a directly-written reference:

  * symbolic addressing on a 2-reference read-modify-write requires no address
    pseudo at all, i.e. a bare scalar VAR_DECL whose DECL_RTL is already
    (mem (symbol_ref));
  * staying below the link stores requires MEM_IN_STRUCT_P, because gcc 2.7's
    true_dependence exempts a fixed-address non-struct reference from
    conflicting with a varying-address struct reference -- a bare scalar
    counter floats above p->next = q and friends every time.

PART 1 below runs 20 declaration spellings and shows that NONE of them gives
symbolic+pinned, except the two that reach the counter through a pointer.

PART 2 is the answer: func_8014AAB8 and func_8014AB20 are `__inline`, and the
upper functions contain OPEN-CODED copies of them.  expand_inline_function does
not go through memory_address/force_reg, so the inlined copy's MEM keeps both
the symbolic address and MEM_IN_STRUCT_P.  One declaration, both shapes.
"""
import os, subprocess, tempfile, re, sys

W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
CC1 = W + "/tools/sn272/cc1-sn0001"
PY = sys.executable

PRELUDE = '''#include "common.h"
typedef struct ObjB { struct ObjB *next; struct ObjB *prev; u8 pad08[0x1C]; u8 pad24[0x50]; } ObjB;
extern void func_80141720(void *);
'''

BODY = '''
void unlink_probe(ObjB *p) {
    if (p->next != NULL) {
        func_80141720(&p->pad24);
        p->prev->next = p->next;
        p->next->prev = p->prev;
        p->next = NULL;
        %s;
    }
}
'''

LISTB = "typedef struct { ObjB head; s32 count; } ListB; extern ListB L;"

CASES = [
    ("bare s32 scalar",                       "extern s32 C;",                       "C--"),
    ("bare u32 scalar",                       "extern u32 C;",                       "C--"),
    ("member of ListB at +0x74",              LISTB,                                 "L.count--"),
    ("member at +0x74 via -= 1",              LISTB,                                 "L.count -= 1"),
    ("one-field wrapper at offset 0",         "typedef struct { s32 count; } W; extern W C;", "C.count--"),
    ("two-field struct at offset 0",          "typedef struct { s32 count; void *dl; } T; extern T C;", "C.count--"),
    ("array s32[] index 0",                   "extern s32 C[];",                     "C[0]--"),
    ("array s32[1] index 0",                  "extern s32 C[1];",                    "C[0]--"),
    ("union {s32;u32} at offset 0",           "typedef union { s32 n; u32 u; } U; extern U C;", "C.n--"),
    ("32-bit bitfield at +0x74",              "typedef struct { ObjB head; s32 count : 32; } ListB; extern ListB L;", "L.count--"),
    ("32-bit unsigned bitfield at offset 0",  "typedef struct { u32 count : 32; } W; extern W C;", "C.count--"),
    ("member through a local ListB *",        LISTB,                                 "{ ListB *l = &L; l->count--; }"),
    ("member through a register ListB *",     LISTB,                                 "{ register ListB *l = &L; l->count--; }"),
    ("array of ListB, constant index",        "typedef struct { ObjB head; s32 count; } ListB; extern ListB L[4];", "L[0].count--"),
    ("nested struct{struct{s32;}} at +0x74",  "typedef struct { ObjB head; struct { s32 n; } c; } ListB; extern ListB L;", "L.c.n--"),
    ("scalar, value routed through a local",  "extern s32 C;",                       "{ s32 n = C; C = n - 1; }"),
    ("member, value routed through a local",  LISTB,                                 "{ s32 n = L.count; L.count = n - 1; }"),
    ("member, load and store split by a join", LISTB + " extern s32 K;",             "{ s32 n = L.count; if (K) { n = 0; } L.count = n - 1; }"),
    ("scalar written out as C = C - 1",       "extern s32 C;",                       "C = C - 1"),
    ("member written out as L.count = L.count - 1", LISTB,                           "L.count = L.count - 1"),
]

# PART 2: the same unlink, once as a standalone __inline function and once
# open-coded into a caller.  Both copies are emitted; compare their shapes.
INLINE_SRC = PRELUDE + LISTB + '''
__inline void listRemove(ObjB *node) {
    if (node->next != NULL) {
        func_80141720(&node->pad24);
        node->prev->next = node->next;
        node->next->prev = node->prev;
        node->next = NULL;
        L.count--;
    }
}

void caller_remove(ObjB *n) {
    listRemove(n);
}
'''


def compile_src(src, flags="-O2 -G0"):
    d = tempfile.mkdtemp()
    cf = os.path.join(d, "v.c")
    open(cf, "w").write(src)
    i = os.path.join(d, "v.i"); s = os.path.join(d, "v.s"); y = os.path.join(d, "y.s")
    if subprocess.call(["cpp", "-nostdinc", "-I" + W + "/include", "-I" + W, cf, "-o", i]) != 0:
        return None
    r = subprocess.run([CC1, i, "-o", s, "-quiet"] + flags.split(),
                       capture_output=True, text=True)
    if r.returncode != 0 or not os.path.exists(s):
        return None
    subprocess.call([PY, W + "/tools/fixup_asm.py", s, y])
    return [l.rstrip() for l in open(y)]


def fn_body(lines, name):
    out, on = [], False
    for l in lines:
        if l.startswith(name + ":"):
            on = True; continue
        if on and ".end" in l:
            break
        t = l.strip()
        if on and t and not t.startswith((".", "#", "$")):
            out.append(t)
    return out


def classify(body):
    txt = "\n".join(body)
    sym = bool(re.search(r'%lo\([A-Z]+(\+\d+)?\)\(\$', txt))
    reg = bool(re.search(r'^\s*la\s+\$', txt, re.M))
    i_null = next((k for k, l in enumerate(body) if re.match(r'sw\s+\$0,0\(\$1[67]\)', l)), None)
    i_ld = next((k for k, l in enumerate(body)
                 if re.search(r'^lw\s+\$\d+,(%lo\([A-Z]|0\(\$3\))', l)), None)
    place = "?"
    if i_null is not None and i_ld is not None:
        place = "PINNED" if i_ld > i_null else "HOISTED"
    return ("symbolic" if sym else ("register (la)" if reg else "?")), place


def main():
    print("PART 1 -- 20 declaration spellings of the counter\n")
    print("%-46s %-14s %s" % ("declaration / spelling", "addressing", "placement"))
    print("-" * 82)
    for name, decl, stmt in CASES:
        lines = compile_src(PRELUDE + decl + "\n" + BODY % stmt)
        if lines is None:
            print("%-46s BUILD FAIL" % name); continue
        form, place = classify(fn_body(lines, "unlink_probe"))
        tag = "   <== ROM's inlined shape" if (form == "symbolic" and place == "PINNED") else ""
        print("%-46s %-14s %s%s" % (name, form, place, tag))

    print("\nPART 2 -- one `__inline` definition, two emitted copies\n")
    lines = compile_src(INLINE_SRC)
    for fn, what in (("listRemove", "out-of-line copy  (= ROM func_8014AAB8)"),
                     ("caller_remove", "inlined copy      (= ROM func_8014ED9C)")):
        body = fn_body(lines, fn)
        form, place = classify(body)
        print("  %-12s %-40s %s / %s" % (fn, what, form, place))
        for l in body[-8:]:
            print("      " + l)
        print()


main()
