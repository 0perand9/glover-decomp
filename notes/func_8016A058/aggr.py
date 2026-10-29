"""Scan func_8016A058.s for the aggregate-member signature.

A global that the ROM reaches by materialising its address (lui/addiu = `la`)
and then loading through that register at 0(reg) is a MEMBER of an aggregate:
gcc 2.7 keeps an address pseudo and MEM_IN_STRUCT_P costs it the fixed-scalar
cse exemption. A global reached as `lui $at,%hi(s); lw $r,%lo(s)($at)` folds to
one insn pair and is a plain scalar. Counting both forms per symbol says which
spelling the C must use."""
import re, sys, collections
PAT = re.compile(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8}) \*/\s+(\S+)\s+(.*)')
la_hi   = re.compile(r'lui\s+\$(\w+), %hi\((D_[0-9A-F]{8})\)')
la_lo   = re.compile(r'addiu\s+\$(\w+), \$(\w+), %lo\((D_[0-9A-F]{8})\)')
fold    = re.compile(r'(?:lw|lh|lhu|lb|lbu|lwc1|sw|sh|sb|swc1)\s+\S+, %lo\((D_[0-9A-F]{8})(?: \+ 0x[0-9A-F]+)?\)\(')
la_cnt   = collections.Counter()
fold_cnt = collections.Counter()
pend = {}
for line in open(sys.argv[1]):
    m = PAT.search(line)
    if not m: continue
    txt = m.group(3) + ' ' + m.group(4)
    h = la_hi.search(txt)
    if h: pend[h.group(1)] = h.group(2); continue
    l = la_lo.search(txt)
    if l and pend.get(l.group(2)) == l.group(3):
        la_cnt[l.group(3)] += 1; pend.pop(l.group(2), None); continue
    f = fold.search(txt)
    if f: fold_cnt[f.group(1)] += 1
syms = set(la_cnt) | set(fold_cnt)
rows = [(la_cnt[s], fold_cnt[s], s) for s in syms]
print(f"{'symbol':14s}{'la(member)':>11s}{'fold(scalar)':>13s}   verdict")
for la, fo, s in sorted(rows, key=lambda r: -r[0]):
    if la == 0: continue
    v = 'MEMBER' if la and not fo else ('mixed' if la and fo else 'scalar')
    print(f"{s:14s}{la:11d}{fo:13d}   {v}")
