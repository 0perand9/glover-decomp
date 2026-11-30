#!/usr/bin/env python
"""scan_fmul_imul.py -- what directly follows every FP multiply in the game's .text, and
what directly follows every integer multiply.

Evidence for tools/fixup_asm.py's rule that an FP multiply directly followed by `mult`
gets a nop between them (the mul->mul pad of rule 7, extended to the one more instruction
the ROM shows it for).

Table 1, for every mul.s / mul.d at address A, by the word at A+4 (and, when that word
is a nop, the word at A+8):

    fmul          mul.s / mul.d                      adjacent | padded (nop between)
    mult          integer multiply, signed            adjacent | padded
    multu         integer multiply, unsigned          adjacent | padded
    div/divu      integer divide                      adjacent | padded
    dmult..ddivu  the 64-bit ones                     adjacent | padded
    other         anything else (not listed)

Table 2, the reverse: for every mult / multu at A, whether an FP multiply follows
adjacent or behind a nop.

A "padded" row is a nop at A+4 with the named instruction at A+8. A nop can be there for
another reason (an empty delay slot cannot: A is a multiply, not a branch), so each row
is printed with its address and owning function to be read.

Run from the checkout root after a build (reads baserom.z64 and build/glover.map):
    python notes/code_8012C5E0/scan_fmul_imul.py [-v]
-v lists the fmul->fmul rows too (over a hundred); without it only their totals.
"""
import re, struct, sys, bisect
ROM = open('baserom.z64', 'rb').read()
LO, HI = 0x8010C920, 0x801BB6A0          # the game's own .text
def w(a): return struct.unpack('>I', ROM[a - 0x800FF000:a - 0x800FF000 + 4])[0]
def is_fmul(x): return (x >> 26) == 0x11 and ((x >> 21) & 0x1F) in (16, 17) and (x & 0x3F) == 2
def special(x, functs): return (x >> 26) == 0 and (x & 0x3F) in functs
def is_mult(x):  return special(x, (0x18,)) and ((x >> 6) & 0x3FF) == 0
def is_multu(x): return special(x, (0x19,)) and ((x >> 6) & 0x3FF) == 0
def is_div(x):   return special(x, (0x1A, 0x1B)) and ((x >> 6) & 0x3FF) == 0
def is_d64(x):   return special(x, (0x1C, 0x1D, 0x1E, 0x1F)) and ((x >> 6) & 0x3FF) == 0
KINDS = [('fmul', is_fmul), ('mult', is_mult), ('multu', is_multu), ('div/divu', is_div), ('dmult..ddivu', is_d64)]
def fmt(x): return 'mul.s' if ((x >> 21) & 0x1F) == 16 else 'mul.d'
def iname(x): return {0x18: 'mult', 0x19: 'multu', 0x1A: 'div', 0x1B: 'divu', 0x1C: 'dmult', 0x1D: 'dmultu', 0x1E: 'ddiv', 0x1F: 'ddivu'}[x & 0x3F]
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
nf = 0
for a in range(LO, HI - 8, 4):
    x = w(a)
    if not is_fmul(x):
        continue
    nf += 1
    y, z = w(a + 4), w(a + 8)
    for k, f in KINDS:
        if f(y):
            rows.setdefault((k, 'adjacent'), []).append((a, fmt(x), y)); break
        if y == 0 and f(z):
            rows.setdefault((k, 'padded'), []).append((a, fmt(x), z)); break
    else:
        rows.setdefault(('other', ''), []).append((a, fmt(x), y))
print('TABLE 1: %d FP multiplies in 0x%08X..0x%08X, by what directly follows' % (nf, LO, HI))
for k, _ in KINDS:
    for st in ('adjacent', 'padded'):
        r = rows.get((k, st), [])
        print('  %-13s %-9s %4d' % (k, st, len(r)))
        if k == 'fmul' and not verbose:
            continue
        for a, f, nx in r:
            print('      0x%08X %-5s -> %-6s %s' % (a, f, fmt(nx) if k == 'fmul' else iname(nx), owner(a)))
print('  %-13s %-9s %4d' % ('other', '', len(rows.get(('other', ''), []))))
rev = {}
ni = 0
for a in range(LO, HI - 8, 4):
    x = w(a)
    if not (is_mult(x) or is_multu(x)):
        continue
    ni += 1
    y, z = w(a + 4), w(a + 8)
    if is_fmul(y):   rev.setdefault((iname(x), 'adjacent'), []).append((a, y))
    elif y == 0 and is_fmul(z): rev.setdefault((iname(x), 'padded'), []).append((a, z))
    else: rev.setdefault((iname(x), 'other'), []).append((a, y))
print('TABLE 2: %d integer multiplies, by whether an FP multiply directly follows' % ni)
for n in ('mult', 'multu'):
    for st in ('adjacent', 'padded'):
        r = rev.get((n, st), [])
        print('  %-6s -> fmul %-9s %4d' % (n, st, len(r)))
        for a, nx in r:
            print('      0x%08X %-5s -> %-5s %s' % (a, n, fmt(nx), owner(a)))
    print('  %-6s -> other %13d' % (n, len(rev.get((n, 'other'), []))))
