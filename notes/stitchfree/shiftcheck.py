#!/usr/bin/env python3
"""The shift test's comparison (notes/STITCH_FREE.md, "Prove nothing is pinned").

    shiftcheck.py B0 B1

B0 and B1 are directories holding glover.elf, glover.z64 and xref.tsv
(xref.py dump) of two links of the same objects: the verified build, and a
throwaway one in which src/code_80133E60.c has 16 bytes of padding at the
head of its .data and 16 at the head of its .bss. Everything from the
object's .data up should then be 16 higher, and everything from its .bss up
32 higher. This prints what is not.
"""
import struct, sys, collections, os

# The object under test. The defaults are src/code_80133E60.c's. Another
# object gives its extents (hex vram) either as shift_obj.sh does,
# SHIFT_EXTENTS="D0 DEND B0 BEND" with "0 0" for a missing section, or as
# shift_test.sh does, SHIFT_DATA0/SHIFT_DATA_END/SHIFT_BSS0/SHIFT_BSS_END with
# SHIFT_BSS0 left unset for an object with no .bss.
_e = lambda k, d: int(os.environ[k], 16) if k in os.environ else d
DATA0, BSS0 = _e('SHIFT_DATA0', 0x801EC740), _e('SHIFT_BSS0', 0x801FA9E0)   # where the pads went in
DATA_END, BSS_END = _e('SHIFT_DATA_END', 0x801EC7A0), _e('SHIFT_BSS_END', 0x801FB298)
if 'SHIFT_DATA0' in os.environ and 'SHIFT_BSS0' not in os.environ:
    BSS0 = 0
if os.environ.get('SHIFT_EXTENTS'):
    DATA0, DATA_END, BSS0, BSS_END = (int(x, 16) for x in os.environ['SHIFT_EXTENTS'].split())
DPAD = BPAD = 16
if DATA0 == 0:                  # no .data pad: the shift starts at the .bss pad
    DATA0 = DATA_END = BSS0
    DPAD = 0
if BSS0 == 0:                   # no .bss pad
    BSS0 = BSS_END = 0xFFFFFFFF
    BPAD = 0
IMG_END = 0x802B0D10
PAD = 16


def f(a):
    """Where address a of the verified build should be in the shifted one."""
    if a is None or not (DATA0 <= a < IMG_END):
        return a
    return a + DPAD + (BPAD if a >= BSS0 else 0)


def mine(a):
    return a is not None and (DATA0 <= a < DATA_END or BSS0 <= a < BSS_END)


def elf_syms(path):
    d = open(path, 'rb').read()
    shoff, = struct.unpack_from('>I', d, 0x20)
    shentsize, shnum, _ = struct.unpack_from('>HHH', d, 0x2E)
    sh = [struct.unpack_from('>IIIIIIIIII', d, shoff + i * shentsize) for i in range(shnum)]
    out = {}
    for s in sh:
        if s[1] == 2:
            so = sh[s[6]][4]
            for j in range(s[5] // 16):
                n, v, sz, info, oth, shndx = struct.unpack_from('>IIIBBH', d, s[4] + j * 16)
                if n and shndx != 0 and (info >> 4) == 1:
                    e = d.index(b'\0', so + n)
                    out[d[so + n:e].decode('latin1')] = (v, shndx == 0xFFF1)
    return out


def rom_of(v):
    if 0x80100040 <= v < 0x801F5680:
        return v - 0x80100040 + 0x1040
    if 0x80100000 <= v < 0x80100040:
        return v - 0x80100000 + 0x1000
    return None


b0, b1 = sys.argv[1], sys.argv[2]
s0, s1 = elf_syms(b0 + '/glover.elf'), elf_syms(b1 + '/glover.elf')

print('1. SYMBOLS')
moved = [n for n in s0 if n in s1 and DATA0 <= s0[n][0] < IMG_END and not s0[n][1]]
ok = [n for n in moved if s1[n][0] == f(s0[n][0])]
print('   %d symbols defined by an object in the shifted region; %d moved as expected' % (len(moved), len(ok)))
for n in moved:
    if n not in ok:
        print('   NOT AS EXPECTED: %s %08X -> %08X' % (n, s0[n][0], s1[n][0]))
absol = sorted((v[0], n) for n, v in s0.items() if v[1] and DATA0 <= v[0] < IMG_END)
rel = [(a, n) for a, n in absol if s1[n][0] == f(a)]
pin = [(a, n) for a, n in absol if s1[n][0] != f(a)]
print('   %d symbols in the shifted region are given their value by a linker script, not by an object:' % len(absol))
print('     %d as an offset from a defined symbol; they moved as expected' % len(rel))
print('       of this object: ' + (', '.join(n for a, n in rel if mine(a)) or 'none'))
print('     %d as a NUMBER; they did not move' % len(pin))
print('       of this object: ' + (', '.join(n for a, n in pin if mine(a)) or 'none'))
print('       of the rest of .data/.bss: %d' % sum(1 for a, n in pin if not mine(a)))
print('   this object\'s own, defined by the object:')
for n in sorted(s0, key=lambda n: s0[n][0]):
    a = s0[n][0]
    if mine(a) and not s0[n][1]:
        print('     %-12s %08X -> %08X  %+d%s' % (n, a, s1[n][0], s1[n][0] - a, '' if s1[n][0] == f(a) else '  ???'))

print('2. RELOCATIONS')
r0 = [l.rstrip('\n').split('\t') for l in open(b0 + '/xref.tsv')]
r1 = [l.rstrip('\n').split('\t') for l in open(b1 + '/xref.tsv')]
assert len(r0) == len(r1)
n_in = n_ok = 0
bad = collections.defaultdict(list)
other = collections.Counter()
for a, b in zip(r0, r1):
    assert a[1:6] == b[1:6], (a, b)
    if not a[7] or a[4] == 'HI16':
        continue
    t0, t1 = int(a[7], 16), int(b[7], 16)
    if mine(t0):
        n_in += 1
        if t1 == f(t0):
            n_ok += 1
        else:
            bad[a[5]].append(a)
    elif t1 != f(t0):
        other[a[5]] += 1
print('   %d references to this object\'s globals; %d followed' % (n_in, n_ok))
for s, l in sorted(bad.items()):
    print('   DID NOT FOLLOW: %s, %d references: %s' % (s, len(l), ', '.join(
        '%s %s@%s' % (x[1].split('/')[-1].replace('.c.o', ''), x[3], x[0]) for x in l)))
print('   references to OTHER symbols of the shifted region that did not follow: %d, to %d symbols' % (sum(other.values()), len(other)))
print('     ' + ' '.join('%s(%d)' % kv for kv in sorted(other.items())[:400]))

print('3. WORDS OF THE IMAGE')
i0 = open(b0 + '/glover.z64', 'rb').read()
i1 = open(b1 + '/glover.z64', 'rb').read()
P0 = DATA0 - 0x80100040 + 0x1040
sites = set()
for a in r0:
    p = rom_of(int(a[0], 16))
    if p is not None:
        sites.add(p)
diff = notsite = 0
for p in range(0, len(i0) - PAD, 4):
    q = p + DPAD if p >= P0 else p
    if i0[p:p + 4] != i1[q:q + 4]:
        diff += 1
        if p not in sites:
            notsite += 1
            if notsite <= 10:
                print('   changed and not a relocation: rom 0x%X %s -> %s' % (p, i0[p:p + 4].hex(), i1[q:q + 4].hex()))
print('   %d words differ between the two images (position-corrected); %d of them are not relocation sites' % (diff, notsite))
hits = []
for p in range(0, len(i0) - 3):
    w, = struct.unpack_from('>I', i0, p)
    if mine(w):
        hits.append((p, w))
al = [(p, w) for p, w in hits if p % 4 == 0 and p not in sites]
un = [(p, w) for p, w in hits if p % 4]
print('   raw words holding an address of this object (verified image, every byte offset): %d' % len(hits))
print('     word-aligned, at a relocation site: %d' % sum(1 for p, w in hits if p % 4 == 0 and p in sites))
print('     word-aligned, NOT at a relocation site: %d %s' % (len(al), ' '.join('rom 0x%X=%08X' % x for x in al)))
half = sum(1 for p, w in un if p % 4 == 2 and (p - 2) in sites and i0[p - 2] >> 2 == 0x0F)
print('     unaligned: %d, of which %d are the low half of a relocated lui followed by the next opcode' % (len(un), half))
for p, w in un:
    if not (p % 4 == 2 and (p - 2) in sites and i0[p - 2] >> 2 == 0x0F):
        print('       other: rom 0x%X=%08X' % (p, w))
