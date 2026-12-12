#!/usr/bin/env python
"""scan_mul_jump_slot.py -- every branch or jump in the game's .text that has an FP
multiply directly in front of it and a nop in its delay slot, by what stands behind
the slot.

Evidence for tools/fixup_asm.py pass 0d (the jump-slot multiply pad): cc1 fills the slot of a `j`
with an FP multiply; tools/fixup_asm.py's pass 0 moves it in front of the jump and
leaves a nop.  When the instruction cc1 wrote directly behind that slot (a label may
stand between) is itself an FP multiply, the ROM has a SECOND nop there -- the
mul->mul pad, decided on the stream as cc1 wrote it:

    cc1                      ROM
    j      $L179             mul.s  $f0,$f2,$f14
     mul.s $f0,$f2,$f14      j      ...
    $L78:                    nop                    the emptied slot
    mul.s  $f0,$f2,$f24      nop                    <- the pad ($L78 is here)
                             mul.s  $f0,$f2,$f24

Columns: kind of branch; `padded` = mul / B / nop / nop / mul; `bare` = mul / B /
nop / mul (no pad); `other` = anything else behind the slot (not listed without -v).
A `bare` row is not by itself a counter-example: cc1 also writes `mul / j` with the
multiply never in the slot (reorder mode, the assembler pads the slot), and then
there was no multiply directly ahead of the next one.  Each row is printed with its
address and owning function so it can be read; for a function that is C the build
is the test.

Run from the checkout root after a build (reads baserom.z64 and build/glover.map):
    python notes/fixup_asm/scan_mul_jump_slot.py [-v]
"""
import re, struct, sys, bisect
ROM = open('baserom.z64', 'rb').read()
LO, HI = 0x8010C920, 0x801BB6A0          # the game's own .text
def w(a): return struct.unpack('>I', ROM[a - 0x800FF000:a - 0x800FF000 + 4])[0]
def is_fmul(x): return (x >> 26) == 0x11 and ((x >> 21) & 0x1F) in (16, 17) and (x & 0x3F) == 2
def kind(x):
    op = x >> 26
    if op == 2: return 'j'
    if op == 3: return 'jal'
    if op == 0 and (x & 0x3F) == 8: return 'jr'
    if op == 0 and (x & 0x3F) == 9: return 'jalr'
    if op == 4 and ((x >> 16) & 0x3FF) == 0: return 'b'
    if op in (4, 5, 6, 7): return 'bcond'
    if op in (20, 21, 22, 23): return 'bcond-likely'
    if op == 1 and ((x >> 16) & 0x1F) in (0, 1): return 'bcond'
    if op == 1 and ((x >> 16) & 0x1F) in (2, 3): return 'bcond-likely'
    if op == 0x11 and ((x >> 21) & 0x1F) == 8:
        return 'bc1-likely' if (x >> 17) & 1 else 'bc1'
    return None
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
    return '%s (%s)' % (n, 'asm' if n in asm else 'C')
verbose = '-v' in sys.argv
rows = {}
for a in range(LO + 4, HI - 12, 4):
    k = kind(w(a))
    if k is None or not is_fmul(w(a - 4)) or w(a + 4) != 0:
        continue
    if w(a + 8) == 0 and is_fmul(w(a + 12)):
        c = 'padded'
    elif is_fmul(w(a + 8)):
        c = 'bare'
    else:
        c = 'other'
    rows.setdefault((k, c), []).append(a)
print('%-14s %7s %7s %7s' % ('branch', 'padded', 'bare', 'other'))
for k in ('j', 'b', 'jal', 'jr', 'jalr', 'bcond', 'bc1', 'bcond-likely', 'bc1-likely'):
    print('%-14s %7d %7d %7d' % (k, len(rows.get((k, 'padded'), [])),
                                 len(rows.get((k, 'bare'), [])), len(rows.get((k, 'other'), []))))
for (k, c), l in sorted(rows.items()):
    if c == 'other' and not verbose:
        continue
    for a in l:
        print('  %-12s %-6s 0x%08X  %s' % (k, c, a, owner(a)))
