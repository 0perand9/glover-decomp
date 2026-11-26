"""objcheck.py -- the comparison half of objcheck.sh (see there)."""
import struct, subprocess, sys

O = sys.argv[1]
args = sys.argv[2:]
VERB = '-v' in args
NMAX = int(args[args.index('-n') + 1]) if '-n' in args else 8

ROMBASE = 0x800FF000                 # vram - ROM offset, for this segment
TEXT = (0x80165340, 0x801779BC)      # the object's .text
RODATA = (0x80107710, 0x80108570)    # its .rodata run (rcsid run 29)
FUNC = (0x8016A058, 0x80171924)      # func_8016A058
POOL = (0x80107B90, 0x801081DC)      # its literals and jump table

rom = open('baserom.z64', 'rb').read()


def words(b):
    b = b + b'\0' * (-len(b) % 4)
    return struct.unpack('>%dI' % (len(b) // 4), b)


def runs(a, b, base):
    """differing runs of words, as (first_vram, n)."""
    out = []; i = 0; n = min(len(a), len(b))
    while i < n:
        if a[i] != b[i]:
            j = i
            while j < n and a[j] != b[j]:
                j += 1
            out.append((base + 4 * i, j - i)); i = j
        else:
            i += 1
    return out


def dis(blob, vma, lo, hi):
    p = O + '/win.bin'
    open(p, 'wb').write(blob[lo - vma:hi - vma])
    r = subprocess.run(['mips-unknown-linux-gnu-objdump', '-D', '-b', 'binary', '-m', 'mips:4300',
                        '-EB', '--adjust-vma=0x%X' % lo, p], capture_output=True, text=True).stdout
    out = []
    for l in r.splitlines():
        f = l.split('\t')
        if len(f) >= 3 and f[0].strip().endswith(':'):
            out.append((f[0].strip()[-9:-1], ' '.join(f[2:])))
    return out


rc = 0
report = []
for name, (lo, hi), fn, (flo, fhi), inner in (('TEXT', TEXT, 'text.bin', FUNC, 'func_8016A058'),
                                               ('RODATA', RODATA, 'rodata.bin', POOL, 'its pool')):
    ours = open(O + '/' + fn, 'rb').read()
    ref = rom[lo - ROMBASE:hi - ROMBASE]
    # the object's sections may be padded to their alignment past the ROM run
    if len(ours) < len(ref) or any(ours[len(ref):]):
        print('%s: LENGTH ours 0x%X, ROM 0x%X (%+d bytes)' % (name, len(ours), len(ref), len(ours) - len(ref)))
        rc = 1
    d = runs(words(ref), words(ours[:len(ref)]), lo)
    nin = sum(n for a, n in d if flo <= a < fhi)
    nout = sum(n for a, n in d) - nin
    print('%-6s 0x%08X..0x%08X  %s: %d words differ   rest of the object: %d' %
          (name, lo, hi, inner, nin, nout))
    if d:
        rc = 1
    for a, n in d[:NMAX]:
        print('    0x%08X  %d word%s' % (a, n, '' if n == 1 else 's'))
        if VERB and name == 'TEXT':
            wlo = max(lo, a - 12); whi = min(hi, a + 4 * n + 12)
            x = dis(ref, lo, wlo, whi); y = dis(ours[:len(ref)], lo, wlo, whi)
            for (ad, r1), (_, o1) in zip(x, y):
                print('      %s  %-34s %s %s' % (ad, r1, '|' if r1 == o1 else '*', o1))
    if len(d) > NMAX:
        print('    ... %d more runs' % (len(d) - NMAX))
print('objcheck: ' + ('IDENTICAL to the ROM (object text and rodata)' if rc == 0 else 'DIFFERENT'))
sys.exit(rc)
