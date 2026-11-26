"""Find f64 constants the C is referencing by the label of their LOW half.

The ROM loads a double as a $f(n)/$f(n+1) pair: `lwc1 $f3,%lo(D_X)` plus
`lwc1 $f2,%lo(D_X + 0x4)`. splat sometimes labels D_X+4 separately, and a
draft that writes `D_X4` as an f32 is naming half a constant. Report every
double the ROM builds this way, with its rodata value, and flag the ones whose
low-half label still appears in sections.c."""
import re, sys, struct, glob
asm = open(sys.argv[1]).read()
src = open(sys.argv[2]).read()
pairs = set(re.findall(r'%lo\((D_[0-9A-F]{8}) \+ 0x4\)', asm))
vals = {}
for f in glob.glob('asm/data/*.rodata.s')+glob.glob('asm/nonmatchings/code_80165340/*.s'):
    cur = None
    for line in open(f):
        m = re.match(r'dlabel (D_[0-9A-F]{8})', line)
        if m: cur = m.group(1); continue
        m = re.search(r'/\* [0-9A-F]+ [0-9A-F]{8} ([0-9A-F]{16}) \*/ \.double (\S+)', line)
        if m and cur: vals[cur] = m.group(2)
for base in sorted(pairs):
    lo = 'D_%08X' % (int(base[2:], 16) + 4)
    used = re.search(rf'(?<![\w.]){lo}(?![\w])', src)
    v = vals.get(base, '?')
    print(f"{base} = {v:<24s} low-half {lo}  {'<-- STILL USED IN C' if used else ''}")
