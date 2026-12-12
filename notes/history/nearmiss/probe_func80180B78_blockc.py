#!/usr/bin/env python3
"""Measure block C's score for several source orderings of the two struct
copies relative to the twelve component updates. Everything else is held
fixed, so the only variable is statement order."""
import os, subprocess, struct, sys

S = os.path.dirname(os.path.abspath(__file__))
BASE = open(S + '/c1.c').read()

COPY_F = "        D_8028F920 = *(Vec3f *)&D_8028F914;\n"
COPY_A = "        D_8028FA0C = *(Vec3f *)&D_8028FA00;\n"
SUB_F = ("        D_8028F914 -= sp10.x;\n"
         "        D_8028F918 -= sp10.y;\n"
         "        D_8028F91C -= sp10.z;\n")
SUB_A = ("        D_8028FA00 -= sp10.x;\n"
         "        D_8028FA04 -= sp10.y;\n"
         "        D_8028FA08 -= sp10.z;\n")
ADD_F = ("        D_8028F914 += D_8029030C.x;\n"
         "        D_8028F918 += D_8029030C.y;\n"
         "        D_8028F91C += D_8029030C.z;\n")
ADD_A = ("        D_8028FA00 += D_8029030C.x;\n"
         "        D_8028FA04 += D_8029030C.y;\n"
         "        D_8028FA08 += D_8029030C.z;\n")

ORIG = COPY_F + COPY_A + SUB_F + SUB_A + ADD_F + ADD_A
assert ORIG in BASE, "block C text not found verbatim"

VARIANTS = {
    'copies_first':        COPY_F + COPY_A + SUB_F + SUB_A + ADD_F + ADD_A,
    'copies_first_swap':   COPY_A + COPY_F + SUB_F + SUB_A + ADD_F + ADD_A,
    'copies_last':         SUB_F + SUB_A + ADD_F + ADD_A + COPY_F + COPY_A,
    'copies_after_subs':   SUB_F + SUB_A + COPY_F + COPY_A + ADD_F + ADD_A,
    'per_vector':          COPY_F + SUB_F + ADD_F + COPY_A + SUB_A + ADD_A,
    'sub_add_per_comp':    COPY_F + COPY_A +
                           "        D_8028F914 -= sp10.x;\n"
                           "        D_8028F914 += D_8029030C.x;\n"
                           "        D_8028F918 -= sp10.y;\n"
                           "        D_8028F918 += D_8029030C.y;\n"
                           "        D_8028F91C -= sp10.z;\n"
                           "        D_8028F91C += D_8029030C.z;\n"
                           "        D_8028FA00 -= sp10.x;\n"
                           "        D_8028FA00 += D_8029030C.x;\n"
                           "        D_8028FA04 -= sp10.y;\n"
                           "        D_8028FA04 += D_8029030C.y;\n"
                           "        D_8028FA08 -= sp10.z;\n"
                           "        D_8028FA08 += D_8029030C.z;\n",
}

import re

for name, body in VARIANTS.items():
    open(S + '/probe.c', 'w').write(BASE.replace(ORIG, body))
    r = subprocess.run(['bash', S + '/build.sh', S + '/probe.c'],
                       capture_output=True, text=True)
    if r.returncode:
        print(f"{name:20s} BUILD FAILED")
        continue
    d = subprocess.run([sys.executable, S + '/segdiff.py', S + '/cand.bin',
                        '80180B78'], capture_output=True, text=True)
    tot = 0
    lines = []
    for ln in d.stdout.splitlines():
        m = re.match(r'\s*seg\s+(\d+)\s+\S+\s+target\s+(\d+)\s+built\s+(\d+)\s+matched\s+(\d+)', ln)
        if m:
            tot += int(m.group(4))
            if m.group(1) == '0':
                lines.append(f"seg0 {m.group(4)}/{m.group(2)} built {m.group(3)}")
    print(f"{name:20s} total={tot:4d}  " + "; ".join(lines))
