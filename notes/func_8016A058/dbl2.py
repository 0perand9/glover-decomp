"""Every f64 the ROM materialises, found from the INSTRUCTIONS not the labels.

A double load is two `lwc1` into a consecutive $f(even)/$f(odd) pair whose
addresses are 4 apart; big-endian o32 puts the high word in the odd register,
so the constant lives at the LOWER address. splat's labels are irrelevant and
frequently wrong -- the constant can start mid-label or between two labels.
Prints each distinct f64 address with its value and how the C names it."""
import re, sys, glob, struct
asm = sys.argv[1]
ADDR = re.compile(r'%lo\((D_[0-9A-F]{8})(?: \+ (0x[0-9A-F]+))?\)')
LW   = re.compile(r'lwc1\s+\$f(\d+), ')
rom = {}
for f in glob.glob('asm/data/*.rodata.s')+glob.glob('asm/nonmatchings/code_80165340/*.s'):
    for line in open(f):
        m = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) ([0-9A-F]{8,16}) \*/', line)
        if m:
            a = int(m.group(1), 16); h = m.group(2)
            for i in range(0, len(h), 8):
                rom[a + i//2] = int(h[i:i+8], 16)
prev = None
found = {}
for line in open(asm):
    mw = re.search(r'/\* [0-9A-F]+ ([0-9A-F]{8}) [0-9A-F]{8} \*/\s+(.*)', line)
    if not mw: continue
    txt = mw.group(2)
    ml, ma = LW.search(txt), ADDR.search(txt)
    if not (ml and ma):
        prev = None; continue
    reg = int(ml.group(1))
    addr = int(ma.group(1)[2:], 16) + (int(ma.group(2), 16) if ma.group(2) else 0)
    if prev and abs(prev[1] - addr) == 4 and abs(prev[0] - reg) == 1:
        lo_addr = min(prev[1], addr)
        hi = rom.get(lo_addr); lo = rom.get(lo_addr + 4)
        if hi is not None and lo is not None:
            v = struct.unpack('>d', struct.pack('>II', hi, lo))[0]
            found[lo_addr] = v
        prev = None; continue
    prev = (reg, addr)
src = open(sys.argv[2]).read()
for a in sorted(found):
    v = found[a]
    named = 'D_%08X' % a
    has = re.search(rf'(?<![\w.]){named}(?![\w])', src)
    lab = 'labelled+used' if has else 'no label / literal'
    print(f"0x{a:08X}  {v!r:<24s} {lab}")
