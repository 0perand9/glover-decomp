#!/usr/bin/env python3
"""Every relocation of every object of the build, resolved to final addresses.

    xref.py dump OUT.tsv [builddir]      write site, target and attribution for every reloc
    xref.py into LO HI [OUT.tsv]         print the references whose TARGET is in [LO, HI)

A row: site_addr  object  section  function  reloc_type  symbol  addend  target  insn
The target is computed the way ld does it (REL relocations: the addend is in
the instruction; a LO16 is paired with the HI16 before it), from the final
ELF's symbol table and the map's per-object section addresses.
"""
import struct, sys, re, glob, os, collections, subprocess

R = {2: '32', 4: '26', 5: 'HI16', 6: 'LO16'}


class Obj:
    def __init__(self, path):
        self.path = path
        d = self.d = open(path, 'rb').read()
        assert d[:4] == b'\x7fELF' and d[5] == 2, path
        shoff, = struct.unpack_from('>I', d, 0x20)
        shentsize, shnum, shstrndx = struct.unpack_from('>HHH', d, 0x2E)
        self.sh = []
        for i in range(shnum):
            self.sh.append(struct.unpack_from('>IIIIIIIIII', d, shoff + i * shentsize))
        stro = self.sh[shstrndx][4]
        self.shname = [self.cstr(stro + s[0]) for s in self.sh]
        self.syms = []
        for i, s in enumerate(self.sh):
            if s[1] == 2:  # SYMTAB
                so = self.sh[s[6]][4]
                for j in range(s[5] // 16):
                    n, v, sz, info, oth, shndx = struct.unpack_from('>IIIBBH', d, s[4] + j * 16)
                    self.syms.append((self.cstr(so + n), v, sz, info, shndx))

    def cstr(self, o):
        e = self.d.index(b'\0', o)
        return self.d[o:e].decode('latin1')

    def relocs(self):
        for i, s in enumerate(self.sh):
            if s[1] != 9:
                continue
            tgt = s[7]
            base = self.sh[tgt][4]
            out = []
            for j in range(s[5] // 8):
                off, info = struct.unpack_from('>II', self.d, s[4] + j * 8)
                word, = struct.unpack_from('>I', self.d, base + off)
                out.append((off, info >> 8, info & 0xFF, word))
            yield tgt, out


def load_map(path):
    """(object, section) -> address, from the map's input-section lines."""
    sec = {}
    pend = None
    for l in open(path, errors='replace'):
        m = re.match(r'^ (\.\w+|COMMON)\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.o)\s*$', l)
        if m:
            a = int(m.group(2), 16)
            if a:
                sec.setdefault((m.group(4), m.group(1)), a)
            continue
        m = re.match(r'^ (\.\w+|COMMON)\s*$', l)
        if m:
            pend = m.group(1)
            continue
        m = re.match(r'^\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+(\S+\.o)\s*$', l)
        if m and pend:
            a = int(m.group(1), 16)
            if a:
                sec.setdefault((m.group(3), pend), a)
        pend = None
    return sec


def load_elf_syms(path):
    o = Obj(path)
    g = {}
    for n, v, sz, info, shndx in o.syms:
        if n and (info >> 4) in (1, 2) and shndx != 0:
            g[n] = v
    return g


def insn(w):
    op = w >> 26
    names = {0x20: 'lb', 0x21: 'lh', 0x23: 'lw', 0x24: 'lbu', 0x25: 'lhu', 0x28: 'sb', 0x29: 'sh', 0x2B: 'sw',
             0x31: 'lwc1', 0x39: 'swc1', 0x35: 'ldc1', 0x3D: 'sdc1', 0x09: 'addiu', 0x0F: 'lui', 0x0D: 'ori',
             0x03: 'jal', 0x02: 'j', 0x22: 'lwl', 0x26: 'lwr', 0x2A: 'swl', 0x2E: 'swr'}
    return names.get(op, 'op%02X' % op)


def dump(out, build='build'):
    secaddr = load_map(f'{build}/glover.map')
    gsym = load_elf_syms(f'{build}/glover.elf')
    rows = []
    objs = sorted(glob.glob(f'{build}/src/**/*.c.o', recursive=True) + glob.glob(f'{build}/asm/**/*.s.o', recursive=True))
    for p in objs:
        o = Obj(p)
        key = p if build == 'build' else p.replace(build + '/', 'build/', 1)
        # function attribution: named symbols per section, sorted
        named = collections.defaultdict(list)
        for n, v, sz, info, shndx in o.syms:
            if n and (info & 0xF) != 3 and shndx not in (0, 0xFFF1, 0xFFF2) and not n.startswith(('.L', '$L', 'L8')):
                named[shndx].append((v, n))
        for k in named:
            named[k].sort()
        for tgt, rl in o.relocs():
            sname = o.shname[tgt]
            sbase = secaddr.get((key, sname))
            if sbase is None:
                continue
            hi = {}
            lasthi = None
            for off, si, ty, word in rl:
                n, v, sz, info, shndx = o.syms[si]
                # symbol's final value
                if (info & 0xF) == 3 or (shndx not in (0, 0xFFF2) and (info >> 4) == 0):
                    # section symbol or local: section base + value
                    if shndx == 0xFFF1:
                        sv = v
                    else:
                        b = secaddr.get((key, o.shname[shndx]))
                        if b is None:
                            sv = None
                        else:
                            sv = b + v
                    disp = n or o.shname[shndx]
                else:
                    sv = gsym.get(n)
                    disp = n
                tname = R.get(ty, str(ty))
                target = None
                add = None
                if ty == 5:
                    lasthi = (si, word & 0xFFFF)
                    hi[si] = word & 0xFFFF
                    rows.append([sbase + off, key, sname, None, tname, disp, None, None, insn(word), sv, si])
                    continue
                if ty == 6:
                    lo = word & 0xFFFF
                    if lo & 0x8000:
                        lo -= 0x10000
                    h = hi.get(si, 0)
                    add = ((h << 16) + lo) & 0xFFFFFFFF
                    if add & 0x80000000:
                        add -= 1 << 32
                elif ty == 2:
                    add = word
                elif ty == 4:
                    add = (word & 0x3FFFFFF) << 2
                if sv is not None and add is not None:
                    target = (sv + add) & 0xFFFFFFFF
                    if ty == 4 and (info & 0xF) != 3 and shndx == 0:
                        target = (sv + add) & 0xFFFFFFFF
                rows.append([sbase + off, key, sname, None, tname, disp, add, target, insn(word), sv, si])
            # resolve HI16 targets from following LO16 with same symbol
            pass
        # attribution
        for r in rows:
            if r[1] == key and r[3] is None:
                r[3] = '?'
        # compute function names
        secidx = {o.shname[i]: i for i in range(len(o.sh))}
        for r in rows:
            if r[1] != key or r[3] != '?':
                continue
            lst = named.get(secidx.get(r[2]), [])
            off = r[0] - secaddr[(key, r[2])]
            name = '-'
            for v, n in lst:
                if v <= off:
                    name = n
                else:
                    break
            r[3] = name
    # HI16 targets: take from the next LO16 row with same object, symbol index
    for i, r in enumerate(rows):
        if r[4] == 'HI16':
            for j in range(i + 1, min(i + 40, len(rows))):
                q = rows[j]
                if q[4] == 'LO16' and q[1] == r[1] and q[10] == r[10]:
                    r[6], r[7] = q[6], q[7]
                    break
    with open(out, 'w') as f:
        for r in rows:
            f.write('\t'.join([
                '%08X' % r[0], r[1].replace('build/', ''), r[2], r[3], r[4], r[5],
                '' if r[6] is None else '%X' % (r[6] & 0xFFFFFFFF),
                '' if r[7] is None else '%08X' % r[7], r[8]]) + '\n')
    print(len(rows), 'relocations ->', out)


def into(lo, hi, path):
    for l in open(path):
        f = l.rstrip('\n').split('\t')
        if f[7] and lo <= int(f[7], 16) < hi:
            print(l, end='')


if __name__ == '__main__':
    if sys.argv[1] == 'dump':
        dump(sys.argv[2], *(sys.argv[3:4]))
    else:
        into(int(sys.argv[2], 16), int(sys.argv[3], 16), sys.argv[4] if len(sys.argv) > 4 else '/tmp/opencode/exp-stitchfree/xref0.tsv')
