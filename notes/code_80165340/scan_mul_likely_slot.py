#!/usr/bin/env python
"""scan_mul_likely_slot.py -- FP multiplies around LIKELY branches in the game's .text.

tools/fixup_asm.py pass 0 models the period assembler taking an FP multiply (mul.s / mul.d,
the pass's whole trigger set) out of a branch's delay slot and putting it in front of the
branch, with a nop left in the slot.  This script asks the ROM whether that also happened
at LIKELY branches, whose slot is annulled when the branch is not taken:

  1. every likely branch whose delay slot holds an FP multiply.  If the assembler always
     hoisted, there is none; any hit is a counterexample to the rule.
  2. every likely branch with a nop in its slot, by what stands directly in front of the
     branch.  cc1 writes a likely branch only when reorg has filled its slot from the
     target, so an EMPTY likely slot means something was taken out of it afterwards.
  3. the candidates the rule produces, `mul ; likely branch ; nop`, split into integer
     likely branches (beql, bnel, blezl, bgtzl, bltzl, bgezl) and FP ones (bc1tl, bc1fl),
     with the word behind the slot (a second nop there is the mul->mul pad the FP sites
     carry) and whether the function is assembly or matching C in the current build.

Run from the checkout root after a build (it reads baserom.z64 and build/glover.map):
    python notes/code_80165340/scan_mul_likely_slot.py
"""
import re, struct, bisect
ROM = open('baserom.z64', 'rb').read()
LO, HI = 0x8010C920, 0x801BB6A0          # the game's own .text
def w(a): return struct.unpack('>I', ROM[a - 0x800FF000:a - 0x800FF000 + 4])[0]
def is_fpmul(x):                          # COP1, fmt S or D, funct 2
    return (x >> 26) == 0x11 and ((x >> 21) & 31) in (16, 17) and (x & 0x3F) == 2
def likely(x):
    """'int' / 'fp' for a likely branch, else None."""
    op = x >> 26
    if op in (0x14, 0x15, 0x16, 0x17): return 'int'               # beql bnel blezl bgtzl
    if op == 1 and ((x >> 16) & 31) in (2, 3, 0x12, 0x13): return 'int'   # bltzl bgezl bltzall bgezall
    if op == 0x11 and ((x >> 21) & 31) == 8 and ((x >> 16) & 2): return 'fp'  # bc1fl bc1tl
    return None
def mnem(x):
    op = x >> 26
    if op == 0x14: return 'beql'
    if op == 0x15: return 'bnel'
    if op == 0x16: return 'blezl'
    if op == 0x17: return 'bgtzl'
    if op == 1: return {2: 'bltzl', 3: 'bgezl', 0x12: 'bltzall', 0x13: 'bgezall'}[(x >> 16) & 31]
    return 'bc1tl' if (x >> 16) & 1 else 'bc1fl'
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

n_likely = {'int': 0, 'fp': 0}
in_slot = []            # 1
empty = {'int': [], 'fp': []}   # 2
for a in range(LO, HI, 4):
    k = likely(w(a))
    if not k: continue
    n_likely[k] += 1
    slot = w(a + 4)
    if is_fpmul(slot): in_slot.append(a)
    if slot == 0: empty[k].append(a)

print("likely branches in the game's .text: %d integer, %d FP" % (n_likely['int'], n_likely['fp']))
print()
print("1. likely branch with an FP multiply IN its delay slot: %d" % len(in_slot))
for a in in_slot:
    print("     %08X %s  in %s (%s)" % ((a, mnem(w(a))) + owner(a)))
print()
print("2. likely branch with a NOP in its delay slot: %d integer, %d FP" % (len(empty['int']), len(empty['fp'])))
for k in ('int', 'fp'):
    mul = [a for a in empty[k] if is_fpmul(w(a - 4))]
    print("     %-7s  FP multiply directly in front: %d    anything else in front: %d" %
          ({'int': 'integer', 'fp': 'FP'}[k], len(mul), len(empty[k]) - len(mul)))
    for a in empty[k]:
        if not is_fpmul(w(a - 4)):
            print("        not a multiply: %08X %s, in front %08X, in %s (%s)" % ((a, mnem(w(a)), w(a - 4)) + owner(a)))
print()
print("3. the rule's candidates, `mul ; likely branch ; nop`:")
tot = {'int': [0, 0], 'fp': [0, 0]}
for k in ('int', 'fp'):
    for a in empty[k]:
        if not is_fpmul(w(a - 4)): continue
        fn, st = owner(a)
        tot[k][st == 'C'] += 1
        nxt = w(a + 8)
        behind = 'nop' if nxt == 0 else ('mul' if is_fpmul(nxt) else '%08X' % nxt)
        print("     %-7s %08X %-6s behind the slot: %-8s %s (%s)" % ({'int': 'integer', 'fp': 'FP'}[k], a, mnem(w(a)), behind, fn, st))
for k in ('int', 'fp'):
    print("   %-7s: %d in assembly, %d in matching C" % ({'int': 'integer', 'fp': 'FP'}[k], tot[k][0], tot[k][1]))
