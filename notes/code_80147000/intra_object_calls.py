#!/usr/bin/env python3
"""Does an object call its own small, earlier-defined functions, or expand them?

cc1 -O3 is -O2 plus -finline-functions: every call to a function defined
EARLIER in the same file and under the size limit is expanded in place, with
no `inline` keyword in the source. So in an -O3 object the only `jal`s into
the object itself go to functions defined LATER than the caller, or to big
ones. An -O2 object calls its small earlier functions like any other.

    intra_object_calls.py 0x80147000 0x8014A5C0 [baserom.z64]

Lists every jal whose target is inside [lo, hi), with the callee's size and
whether it is defined ahead of the caller. Function starts are taken from
build/glover.map (run after a build).
"""
import re, struct, sys
lo, hi = int(sys.argv[1], 16), int(sys.argv[2], 16)
rom = open(sys.argv[3] if len(sys.argv) > 3 else 'baserom.z64', 'rb').read()
starts = set()
for m in re.finditer(r'^\s+0x(?:00000000)?(80[0-9a-f]{6})\s+([A-Za-z_]\w*)$', open('build/glover.map').read(), re.M):
    a = int(m.group(1), 16)
    if lo <= a < hi and not m.group(2).startswith(('.L', 'D_', 'jtbl')):
        starts.add(a)
word = lambda a: struct.unpack('>I', rom[a - 0x80100000 + 0x1000:][:4])[0]
tg = {}
for a in range(lo, hi, 4):
    w = word(a)
    if w >> 26 == 3:
        t = 0x80000000 | ((w & 0x3FFFFFF) << 2)
        if lo <= t < hi:
            starts.add(t)
            tg.setdefault(t, []).append(a)
st = sorted(starts)
size = {s: ((st[i + 1] if i + 1 < len(st) else hi) - s) // 4 for i, s in enumerate(st)}
owner = lambda a: max([s for s in st if s <= a] or [lo])
rows = {}
for t, sites in tg.items():
    for a in sites:
        rows[(owner(a), t)] = rows.get((owner(a), t), 0) + 1
small_earlier = 0
for (f, t), n in sorted(rows.items()):
    kind = 'EARLIER' if t < f else ('self' if t == f else 'later')
    if kind == 'EARLIER' and size[t] <= 60:
        small_earlier += n
    print('func_%08X -> func_%08X x%d   callee %4d words, defined %s' % (f, t, n, size[t], kind))
print('\njal sites to an EARLIER function of <= 60 words: %d' % small_earlier)
