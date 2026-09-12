#!/usr/bin/env python3
"""Segment 9 (0x801816AC): the ROM order is
    copy1  0x8029F9AC <- D_8029030C
    store  0x8029F9B0 += 0x8029F9A8 + 20.0f
    zeros  0x8029F9D8 / D4 / D0
    copy2  0x8029F9B8 <- 0x8029F9AC
and it materialises 0x8029F9AC into two different registers, so cse must not
share the address. Both facts constrain the spelling: the two references to
0x8029F9AC have to be structurally different rtx, and the store has to
conflict with copy2's source under memrefs_conflict_p (same SYMBOL_REF) or
sched1 hoists copy2 above it. Measure the combinations."""
import os, re, subprocess, sys

S = os.path.dirname(os.path.abspath(__file__))
BASE = open(S + '/c1.c').read()

ORIG = """                    D_8029F9AC = D_8029030C;
                    D_8029F9B0 += D_8029F9A8 + 20.0f;
                    D_8029F9D0 = D_8029F9D4 = D_8029F9D8 = 0.0f;
                    D_8029F978.unk40 = D_8029F978.unk34;"""
assert ORIG in BASE

Z = "                    D_8029F9D0 = D_8029F9D4 = D_8029F9D8 = 0.0f;\n"
ZM = ("                    D_8029F978.unk58.x = D_8029F978.unk58.y ="
      " D_8029F978.unk58.z = 0.0f;\n")


def body(c1, st, c2, z=Z):
    return ("                    " + c1 + "\n"
            "                    " + st + "\n"
            + z +
            "                    " + c2)


VARIANTS = {
    'v1_current': body("D_8029F9AC = D_8029030C;",
                       "D_8029F9B0 += D_8029F9A8 + 20.0f;",
                       "D_8029F978.unk40 = D_8029F978.unk34;"),
    'v2_memstore': body("D_8029F978.unk34 = D_8029030C;",
                        "D_8029F9AC.y += D_8029F9A8 + 20.0f;",
                        "D_8029F9B8 = D_8029F9AC;"),
    'v3_nested': body("D_8029F9AC = D_8029030C;",
                      "D_8029F978.unk34.y += D_8029F978.unk30 + 20.0f;",
                      "D_8029F978.unk40 = D_8029F978.unk34;"),
    'v4_swap': body("D_8029F978.unk34 = D_8029030C;",
                    "D_8029F9B0 += D_8029F9A8 + 20.0f;",
                    "D_8029F9B8 = D_8029F9AC;"),
    'v5_nested_scalarsrc': body("D_8029F9AC = D_8029030C;",
                                "D_8029F978.unk34.y += D_8029F9A8 + 20.0f;",
                                "D_8029F978.unk40 = D_8029F978.unk34;"),
    'v6_split_store': body("D_8029F9AC = D_8029030C;",
                           "D_8029F9AC.y = D_8029F9B0 + (D_8029F9A8 + 20.0f);",
                           "D_8029F978.unk40 = D_8029F978.unk34;"),
    'v7_memzeros': body("D_8029F9AC = D_8029030C;",
                        "D_8029F9B0 += D_8029F9A8 + 20.0f;",
                        "D_8029F978.unk40 = D_8029F978.unk34;", ZM),
    'v8_camsrc': body("D_8029F9AC = D_8029030C;",
                      "D_8029F9B0 += D_8029F9A8 + 20.0f;",
                      "D_8029F9B8 = D_8029F978.unk34;"),
}

for name, b in VARIANTS.items():
    open(S + '/probe.c', 'w').write(BASE.replace(ORIG, b))
    r = subprocess.run(['bash', S + '/build.sh', S + '/probe.c'],
                       capture_output=True, text=True)
    if r.returncode:
        print(f"{name:22s} BUILD FAILED")
        continue
    d = subprocess.run([sys.executable, S + '/segdiff.py', S + '/cand.bin',
                        '80180B78'], capture_output=True, text=True)
    tot, per, built = 0, {}, '?'
    for ln in d.stdout.splitlines():
        if ln.startswith('target '):
            built = ln.split('built ')[1].split()[0]
        m = re.match(r'\s*seg\s+(\d+)\s+\S+\s+target\s+(\d+)\s+built\s+(\d+)\s+matched\s+(\d+)', ln)
        if m:
            tot += int(m.group(4))
            per[m.group(1)] = (m.group(4), m.group(2))
    s9 = per.get('9', ('?', '?'))
    print(f"{name:22s} len={built}  total={tot:4d}  seg9 {s9[0]}/{s9[1]}")
