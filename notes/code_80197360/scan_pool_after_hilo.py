#!/usr/bin/env python
"""scan_pool_after_hilo.py -- every pooled FP-literal load in the game's .text that sits
within two instructions of an mfhi/mflo, with and without padding.

A pooled literal load is what tools/fixup_asm.py pass 2 writes for cc1's li.s / li.d:
    lui $at,%hi(X) ; lwc1 $fN,%lo(X)($at) [; lwc1 $fN-1,%lo(X+4)($at)]
with X in the image's read-only data. For each one the three words in front of the lui
are classified:

    D0        mfhi/mflo directly in front of the lui                (no padding)
    D0+2nop   mfhi/mflo, nop, nop, lui                              (what gas adds at a
                                                                     section switch)
    D1        mfhi/mflo, one instruction, lui                       (no padding)
    D1+1nop   mfhi/mflo, one instruction, nop, lui                  (gas's padding)
    other     an mfhi/mflo within three words in some other shape   (printed in full)

Run from the checkout root after a build (it reads baserom.z64 and build/glover.map):
    python notes/code_80197360/scan_pool_after_hilo.py
"""
import re, struct, sys, bisect
ROM = open('baserom.z64', 'rb').read()
LO, HI = 0x8010C920, 0x801BB6A0          # the game's own .text
RLO, RHI = 0x80100000, 0x8010D000        # read-only data of the main segment
def w(a): return struct.unpack('>I', ROM[a - 0x800FF000:a - 0x800FF000 + 4])[0]
def is_hilo(x): return (x & 0xFFFF07FF) in (0x00000010, 0x00000012)      # mfhi rd / mflo rd
def name(x): return 'mfhi' if (x & 0x3F) == 0x10 else 'mflo'
funcs = []
for l in open('build/glover.map'):
    m = re.match(r'\s+0x([0-9a-f]{8,16})\s+(\w+)(\.NON_MATCHING)?\s*$', l)
    if m:
        a = int(m.group(1), 16) & 0xFFFFFFFF
        if LO <= a < HI and m.group(2).startswith('func_'):
            funcs.append((a, m.group(2), bool(m.group(3))))
asm = {n for a, n, nm in funcs if nm}
fl = sorted({(a, n) for a, n, nm in funcs})
addrs = [a for a, n in fl]
def owner(a):
    i = bisect.bisect_right(addrs, a) - 1
    n = fl[i][1]
    return n, ('asm' if n in asm else 'C')
rows = {}
loads = 0
for a in range(LO, HI, 4):
    x = w(a)
    if x >> 16 != 0x3C01:                 # lui $at,imm
        continue
    y = w(a + 4)
    if y >> 26 != 0x31 or ((y >> 21) & 31) != 1:      # lwc1 $f,imm($at)
        continue
    hi = x & 0xFFFF; lo = y & 0xFFFF
    tgt = (hi << 16) + (lo - 0x10000 if lo & 0x8000 else lo)
    if not (RLO <= tgt < RHI):
        continue
    loads += 1
    p1, p2, p3 = w(a - 4), w(a - 8), w(a - 12)
    if is_hilo(p1):                      kind, t = 'D0', p1
    elif p1 == 0 and p2 == 0 and is_hilo(p3): kind, t = 'D0+2nop', p3
    elif is_hilo(p2) and p1 != 0:        kind, t = 'D1', p2
    elif p1 == 0 and p2 != 0 and is_hilo(p3): kind, t = 'D1+1nop', p3
    elif is_hilo(p2) or is_hilo(p3):     kind, t = 'other', p2 if is_hilo(p2) else p3
    else: continue
    dbl = (w(a + 8) >> 26 == 0x31 and ((w(a + 8) >> 21) & 31) == 1 and (w(a + 8) & 0xFFFF) == ((lo + 4) & 0xFFFF))
    rows.setdefault(kind, []).append((a, name(t), 'li.d' if dbl else 'li.s', tgt) + owner(a) + (p3, p2, p1))
print('pooled FP-literal loads in 0x%08X..0x%08X: %d' % (LO, HI, loads))
for k in ('D0', 'D0+2nop', 'D1', 'D1+1nop', 'other'):
    r = rows.get(k, [])
    print('%-8s %d' % (k, len(r)))
    for a, t, li, tgt, fn, st, p3, p2, p1 in r:
        print('   0x%08X  %s, then %s of 0x%08X   %s (%s)   [%08X %08X %08X]' % (a, t, li, tgt, fn, st, p3, p2, p1))
