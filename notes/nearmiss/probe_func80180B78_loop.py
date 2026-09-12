#!/usr/bin/env python3
"""Segments 11 and 12: the ROM puts the strlen loop's counter in $s0, its giv
in $s1, and the later byte count in $s0 again. Measure candidate spellings."""
import os, re, subprocess, sys

S = os.path.dirname(os.path.abspath(__file__))
BASE = open(S + '/c1.c').read()

ORIG = """                for (i = 0; i < strlen(D_802846F8); i++) {
                    if (D_802846F8[i] == ' ') {
                        D_802846F8[i] = '_';
                    }
                }
                D_801FAA18 = func_8010D4DC(D_802846F8, 0);
                len = D_801FB260 - D_801EC768;
                if (len & 0xF) {
                    len += 0x10 - len % 0x10;
                }
                *(s32 *)D_801EC768 = len;
                func_8010D728(D_801FAA18, D_801EC768, len);"""
assert ORIG in BASE

VARIANTS = {
    'baseline': ORIG,
    'reuse_i_as_len': """                for (i = 0; i < strlen(D_802846F8); i++) {
                    if (D_802846F8[i] == ' ') {
                        D_802846F8[i] = '_';
                    }
                }
                D_801FAA18 = func_8010D4DC(D_802846F8, 0);
                i = D_801FB260 - D_801EC768;
                if (i & 0xF) {
                    i += 0x10 - i % 0x10;
                }
                *(s32 *)D_801EC768 = i;
                func_8010D728(D_801FAA18, D_801EC768, i);""",
    'ptr_in_loop': """                q = D_802846F8;
                for (i = 0; i < strlen(D_802846F8); i++, q++) {
                    if (*q == ' ') {
                        *q = '_';
                    }
                }
                D_801FAA18 = func_8010D4DC(D_802846F8, 0);
                len = D_801FB260 - D_801EC768;
                if (len & 0xF) {
                    len += 0x10 - len % 0x10;
                }
                *(s32 *)D_801EC768 = len;
                func_8010D728(D_801FAA18, D_801EC768, len);""",
    'ptr_body_incr': """                q = D_802846F8;
                for (i = 0; i < strlen(D_802846F8); i++) {
                    if (*q == ' ') {
                        *q = '_';
                    }
                    q++;
                }
                D_801FAA18 = func_8010D4DC(D_802846F8, 0);
                len = D_801FB260 - D_801EC768;
                if (len & 0xF) {
                    len += 0x10 - len % 0x10;
                }
                *(s32 *)D_801EC768 = len;
                func_8010D728(D_801FAA18, D_801EC768, len);""",
}

# 'q' only exists in the pointer variants; declare it there.
DECL = "    s32 len;\n"
assert DECL in BASE


def score(src, label):
    open(S + '/probe.c', 'w').write(src)
    r = subprocess.run(['bash', S + '/build.sh', S + '/probe.c'],
                       capture_output=True, text=True)
    if r.returncode:
        print(f"{label:18s} BUILD FAILED: {r.stderr.strip().splitlines()[-1:]} ")
        return
    d = subprocess.run([sys.executable, S + '/segdiff.py', S + '/cand.bin',
                        '80180B78'], capture_output=True, text=True)
    tot, per = 0, {}
    for ln in d.stdout.splitlines():
        m = re.match(r'\s*seg\s+(\d+)\s+\S+\s+target\s+(\d+)\s+built\s+(\d+)\s+matched\s+(\d+)', ln)
        if m:
            tot += int(m.group(4))
            per[m.group(1)] = (m.group(4), m.group(2), m.group(3))
    s11 = per.get('11', ('?', '?', '?'))
    s12 = per.get('12', ('?', '?', '?'))
    print(f"{label:18s} total={tot:4d}  seg11 {s11[0]}/{s11[1]}  seg12 {s12[0]}/{s12[1]}")


for name, body in VARIANTS.items():
    src = BASE.replace(ORIG, body)
    if 'q = D_802846F8' in body:
        src = src.replace(DECL, DECL + "    char *q;\n")
    score(src, name)
