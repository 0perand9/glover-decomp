#!/usr/bin/env python3
"""Project-wide counts for notes/STITCH_FREE.md, from a verified build.

    census.py XREF.tsv RANGES.tsv      (xref.py dump; asmranges.py)

Who references each address of .data and .bss (C, functions still assembly,
blobs), how the addresses only one object references are ordered, which
names the link takes from a number, and which address-valued words of the
image no relocation covers.
"""
import sys, re, struct, collections, bisect, glob
sys.path.insert(0, 'notes/stitchfree')
import kinds

X, RG = sys.argv[1], sys.argv[2]
rows = kinds.load(X, RG)
TEXT = (0x8010C920, 0x801D41CC)
DATA = (0x801D41CC, 0x801F5680)
BSS = (0x801F5680, 0x802B0D10)
SDK_TEXT = 0x801BF918          # the libraries start here (Makefile, sprite.c's note)


def obj(f):
    m = re.match(r'src/code_80([0-9A-F]{6})\.c\.o', f[1])
    return int(m.group(1), 16) if m else f[1]


ref = collections.defaultdict(set)
kind = collections.defaultdict(set)
for f in rows:
    if f[7] and f[4] != 'HI16':
        t = int(f[7], 16)
        ref[t].add(obj(f))
        kind[t].add(f[-1])

# the labels splat gave the blobs
labels = collections.Counter()
for p in glob.glob('asm/data/*.s'):
    sec = 'data' if p.endswith('.data.s') else 'bss' if p.endswith('.bss.s') else 'rodata'
    labels[sec] += len(re.findall(r'^dlabel ', open(p).read(), re.M))
print('labels in the assembly blobs: .data %d, .bss %d, .rodata %d' % (labels['data'], labels['bss'], labels['rodata']))

for name, (lo, hi) in (('.data', DATA), ('.bss', BSS)):
    syms = sorted(t for t in ref if lo <= t < hi)
    game = [t for t in syms if all(isinstance(o, int) for o in ref[t])]
    one = [(t, next(iter(ref[t]))) for t in syms if len(ref[t]) == 1 and isinstance(next(iter(ref[t])), int)]
    objs = sorted(set(o for t, o in one))
    runs = [[one[0][1], 1, one[0][0], one[0][0]]]
    for t, o in one[1:]:
        if runs[-1][0] == o:
            runs[-1][1] += 1
            runs[-1][3] = t
        else:
            runs.append([o, 1, t, t])
    back = sum(1 for a, b in zip(runs, runs[1:]) if b[0] < a[0])
    nruns = collections.Counter(r[0] for r in runs)
    # an object is "one block" when no other object's single-owner symbol lies inside its span
    span = {}
    for t, o in one:
        a, b = span.get(o, (t, t))
        span[o] = (min(a, t), max(b, t))
    clean = [o for o in objs if not any(span[o][0] < t < span[o][1] and p != o for t, p in one)]
    # ascending: the objects' first single-owner symbols in text order
    firsts = [span[o][0] for o in objs]
    asc = sum(1 for a, b in zip(firsts, firsts[1:]) if b > a)
    print('%s: %d addresses referenced; %d by game objects only; %d by exactly one object' % (name, len(syms), len(game), len(one)))
    print('   those %d span %d objects in %d runs, %d steps back to a lower object' % (len(one), len(objs), len(runs), back))
    print('   objects whose own symbols are ONE run with nobody else\'s inside: %d of %d  (%s)' % (
        len(clean), len(objs), ' '.join('%06X' % o for o in clean)))
    print('   objects in several runs: ' + ' '.join('%06X:%d' % (o, n) for o, n in sorted(nruns.items()) if n > 1))
    print('   first-symbol addresses ascend with text order at %d of %d steps' % (asc, len(objs) - 1))
    k = collections.Counter()
    for t in syms:
        k['+'.join(sorted(kind[t]))] += 1
    print('   by what references them: ' + ', '.join('%s %d' % kv for kv in sorted(k.items())))

print()
print('NAMES THE LINK TAKES FROM A NUMBER')
defined = {}
for l in open(sys.argv[3]) if len(sys.argv) > 3 else []:
    n, f = l.split()
    defined[n] = f
used = collections.Counter(f[5] for f in rows if f[4] != 'HI16')
for path in ('linker_scripts/undefined_syms_auto.txt', 'linker_scripts/undefined_funcs_auto.txt', 'linker_scripts/hardcoded_syms.txt'):
    names = []
    for l in open(path):
        m = re.match(r'^([.\w]+) = (0x[0-9A-Fa-f]+);', l)
        if m:
            names.append((m.group(1), int(m.group(2), 16)))
    rel = len(re.findall(r'^[.\w]+ = \w+ \+ ', open(path).read(), re.M))
    inimg = [(n, v) for n, v in names if 0x80100000 <= v < BSS[1]]
    u = [(n, v) for n, v in inimg if used[n]]
    print('  %s: %d numbers (%d more are offsets from a symbol); %d inside the image; %d of those are referenced, by %d relocations' % (
        path.split('/')[-1], len(names), rel, len(inimg), len(u), sum(used[n] for n, v in u)))
    c = collections.Counter('.text' if v < TEXT[1] and v >= TEXT[0] else '.rodata' if v < TEXT[0] else '.data' if v < DATA[1] else '.bss' for n, v in u)
    print('      referenced ones by section: ' + ', '.join('%s %d' % kv for kv in sorted(c.items())))

print()
print('ADDRESS-VALUED WORDS NO RELOCATION COVERS')
rom = open('baserom.z64', 'rb').read()
sites = set(int(f[0], 16) for f in rows)
for name, lo, hi in (('.rodata', 0x80100040, TEXT[0]), ('.data', DATA[0], DATA[1])):
    n = cov = 0
    tg = collections.Counter()
    for v in range((lo + 3) & ~3, hi - 3, 4):
        w, = struct.unpack_from('>I', rom, v - 0x80100040 + 0x1040)
        if 0x80100000 <= w < BSS[1]:
            n += 1
            if v in sites:
                cov += 1
            else:
                tg['.rodata' if w < TEXT[0] else '.text' if w < TEXT[1] else '.data' if w < DATA[1] else '.bss'] += 1
    print('  %s: %d words hold a value inside the image; %d are relocations; %d are raw numbers (pointing into: %s)' % (
        name, n, cov, n - cov, ', '.join('%s %d' % kv for kv in sorted(tg.items()))))
