"""List every cross-case jump: a j/jal inside one case's ROM range whose
target lands inside a DIFFERENT case's range (tail excluded). These are the
arms a plain `break` cannot express."""
import re, sys
RANGES = []
for line in open(sys.argv[2]):
    p = line.split()
    if len(p) == 4 and p[0] != 'case(s)':
        try: RANGES.append((p[0], int(p[1],16), int(p[2],16)))
        except ValueError: pass
TAIL = 0x80171480
def owner(a):
    for n, lo, hi in RANGES:
        if lo <= a < hi: return n
    return None
PAT = re.compile(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8}) \*/\s+(j|jal)\s+(\S+)')
for line in open(sys.argv[1]):
    m = PAT.search(line)
    if not m: continue
    at, word, op = int(m.group(1),16), int(m.group(2),16), m.group(3)
    tgt = ((at + 4) & 0xF0000000) | ((word & 0x03FFFFFF) << 2)
    if tgt == TAIL: continue
    src, dst = owner(at), owner(tgt)
    if src and dst and src != dst:
        print(f"{src:>10s} -> {dst:<10s}  {op:3s} at {at:08X} -> {tgt:08X}")
