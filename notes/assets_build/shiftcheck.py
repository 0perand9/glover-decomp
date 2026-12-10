#!/usr/bin/env python3
"""Check that every reference to the asset region followed a shift.

    shiftcheck.py B0 B1

B0 and B1 each hold one link of the tree (shift_test.sh writes them):
glover.z64, er.elf (the same link with --emit-relocs) and assets_syms.ld
(the pack's addresses). B0 is the unedited build, B1 the one whose asset
files moved. Run inside the nix-shell (it calls objdump).

  1. Every relocation in the ROM's code and data against a symbol inside the
     asset region is a reference. Its address (HI16+LO16 pair, or a 32-bit
     word) is read back out of each ROM; in B1 it must have moved by exactly
     what its symbol moved.
  2. Below the region, the two ROMs may differ only at those references and
     in the header checksum.
  3. Raw references: any `lui` whose immediate is inside the region (as a
     cart address 0xB0xxxxxx or a physical one 0x10xxxxxx) and any data word
     inside it that is NOT a relocation site. Those would not follow a shift.
"""
import os
import re
import subprocess
import struct
import sys

REGION = (0x0F6680, 0x800000)
BASES = (0xB0000000, 0x10000000)
CROSS = os.environ.get("CROSS", "mips-unknown-linux-gnu-")


def in_region(v):
    return any(b + REGION[0] <= v < b + REGION[1] for b in BASES)


def sections(elf):
    """name -> (vma, lma, size) from objdump -h."""
    out = subprocess.run([CROSS + "objdump", "-h", elf], capture_output=True,
                         text=True, check=True).stdout
    secs = {}
    for m in re.finditer(r"^\s*\d+\s+(\S+)\s+([0-9a-f]+)\s+([0-9a-f]+)\s+([0-9a-f]+)",
                         out, re.M):
        secs[m.group(1)] = (int(m.group(3), 16), int(m.group(4), 16), int(m.group(2), 16))
    return secs


def symbols(elf):
    out = subprocess.run([CROSS + "nm", elf], capture_output=True, text=True,
                         check=True).stdout
    syms = {}
    for line in out.splitlines():
        p = line.split()
        if len(p) == 3:
            syms[p[2]] = int(p[0], 16)
    return syms


def relocs(elf):
    """[(rom offset, type, symbol)] in table order, every section."""
    out = subprocess.run([CROSS + "objdump", "-r", elf], capture_output=True,
                         text=True, check=True).stdout
    secs = sections(elf)
    res = []
    lma = None
    for line in out.splitlines():
        m = re.match(r"RELOCATION RECORDS FOR \[(\S+)\]:", line)
        if m:
            lma = secs[m.group(1)][1] if m.group(1) in secs else None
            continue
        m = re.match(r"([0-9a-f]{8})\s+(R_MIPS_\w+)\s+(\S+)", line)
        if m and lma is not None:
            res.append((lma + int(m.group(1), 16), m.group(2), m.group(3)))
    return res


def word(rom, off):
    return struct.unpack_from(">I", rom, off)[0]


def sites(elf, rom):
    """Asset references: {(first site offset, symbol): (kind, offsets, address)}."""
    syms = symbols(elf)
    rel = [r for r in relocs(elf) if r[2] in syms and in_region(syms[r[2]])]
    refs = {}
    pending = {}
    for off, typ, sym in rel:
        if typ == "R_MIPS_32":
            refs[(off, sym)] = ("word", (off,), word(rom, off))
        elif typ == "R_MIPS_HI16":
            pending.setdefault(sym, []).append(off)
        elif typ == "R_MIPS_LO16":
            lo = word(rom, off) & 0xFFFF
            lo -= 0x10000 if lo & 0x8000 else 0
            his = pending.pop(sym, [])
            if not his:
                # A second LO16 against the same HI16 (cse reused the lui).
                refs[(off, sym)] = ("lo", (off,), lo)
                continue
            for hi in his:
                v = ((word(rom, hi) & 0xFFFF) << 16) + lo
                refs[(hi, sym)] = ("pair", (hi, off), v & 0xFFFFFFFF)
        else:
            refs[(off, sym)] = (typ, (off,), None)
    for sym, his in pending.items():
        for hi in his:
            refs[(hi, sym)] = ("hi-unpaired", (hi,), None)
    return refs, syms


def text_ranges(elf):
    """ROM ranges of every input .text section, from the link map."""
    secs = sections(elf)
    mp = open(os.path.splitext(elf)[0] + ".map", errors="replace").read()
    out = []
    for m in re.finditer(r"^ \.text\s+0x([0-9a-f]+)\s+0x([0-9a-f]+)\s+\S", mp, re.M):
        out.append((int(m.group(1), 16), int(m.group(2), 16)))
    rom = []
    for vma, size in out:
        for v, l, n in secs.values():
            if v <= vma < v + n:
                rom.append((vma - v + l, vma - v + l + size))
                break
    return rom


def raw_scan(elf, rom, covered):
    """lui of a region address in .text; a region word anywhere else."""
    text = text_ranges(elf)

    def is_text(off):
        return any(a <= off < b for a, b in text)

    found = []
    for off in range(0x1000, REGION[0], 4):
        w = word(rom, off)
        if off in covered:
            continue
        if is_text(off):
            if (w >> 26) == 0x0F and (w >> 21) & 0x1F == 0:   # lui
                imm = (w & 0xFFFF) << 16
                if any(b + REGION[0] - 0x10000 <= imm < b + REGION[1] + 0x10000
                       for b in BASES):
                    found.append((off, "text lui 0x%04X" % (w & 0xFFFF)))
        elif BASES[0] + REGION[0] <= w < BASES[0] + REGION[1]:
            found.append((off, "data word 0x%08X" % w))
    return found


def main():
    b0, b1 = sys.argv[1:3]
    rom0 = open(os.path.join(b0, "glover.z64"), "rb").read()
    rom1 = open(os.path.join(b1, "glover.z64"), "rb").read()
    refs0, syms0 = sites(os.path.join(b0, "er.elf"), rom0)
    refs1, syms1 = sites(os.path.join(b1, "er.elf"), rom1)
    bad = 0
    if set(refs0) != set(refs1):
        print("FAIL: the two links have different reference sites")
        bad += 1
    moved = {s for s in syms0 if s in syms1 and in_region(syms0[s]) and syms0[s] != syms1[s]}
    followed = stayed = 0
    per_sym = {}
    covered = set()
    for key in sorted(refs0):
        kind, offs, v0 = refs0[key]
        covered.update(offs)
        sym = key[1]
        _, _, v1 = refs1.get(key, (None, None, None))
        if kind not in ("pair", "word", "lo"):
            print("note: %s at 0x%06X is a %s; not value-checked" % (sym, key[0], kind))
            continue
        want = (v0 + syms1[sym] - syms0[sym]) & 0xFFFFFFFF
        if kind == "lo":
            want &= 0xFFFF
            want -= 0x10000 if want & 0x8000 else 0
        if v1 != want:
            print("FAIL: %s at ROM 0x%06X reads 0x%08X, want 0x%08X" % (sym, key[0], v1, want))
            bad += 1
        elif sym in moved:
            followed += 1
            per_sym[sym] = per_sym.get(sym, 0) + 1
        else:
            stayed += 1
    differ = [o for o in range(0x40, REGION[0], 4)
              if rom0[o:o + 4] != rom1[o:o + 4] and o not in covered]
    for o in differ[:20]:
        print("FAIL: ROM 0x%06X differs and is no asset reference" % o)
    bad += len(differ)
    hdr = rom0[0x10:0x18] != rom1[0x10:0x18]
    raw = raw_scan(os.path.join(b0, "er.elf"), rom0, covered)

    print("asset symbols: %d, of which %d moved" %
          (sum(1 for s in syms0 if in_region(syms0[s])), len(moved)))
    print("reference sites: %d (%d HI16/LO16 pairs or words checked)" %
          (len(refs0), followed + stayed))
    print("  to moved files:   %d, every one followed its file" % followed
          if not bad else "  to moved files:   %d followed" % followed)
    print("  to unmoved files: %d, unchanged" % stayed)
    unref = sorted(s for s in moved if s not in per_sym)
    print("moved symbols with no reference in the code: %d%s" %
          (len(unref), (" (" + ", ".join(unref) + ")") if unref else ""))
    print("bytes below the region that differ outside references: %d words" % len(differ))
    print("header checksum: %s" % ("recomputed (differs, as it must)" if hdr else "unchanged"))
    print("raw asset addresses in code/data (not via a symbol): %d" % len(raw))
    for off, what in raw:
        print("  ROM 0x%06X  %s" % (off, what))
    print("RESULT: %s" % ("PASS" if not bad else "FAIL (%d)" % bad))
    return 1 if bad else 0


if __name__ == "__main__":
    sys.exit(main())
