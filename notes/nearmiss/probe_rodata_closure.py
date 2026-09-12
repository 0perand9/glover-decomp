#!/usr/bin/env python3
"""Reference closure across the new rodata boundary at 0x80106548.

Strict adjacent-%hi/%lo scan of the whole .text: for every pair
  lui  $r, hi        (and the matching low half within a short window)
report which function references which address in 0x80106400..0x80106600, and
whether the referencing function is below or at/above the text split 0x8014E760.
"""
import struct, bisect

import os.path
_W = os.path.dirname(os.path.dirname(os.path.dirname(os.path.abspath(__file__))))
ROM = open(os.path.join(_W, "baserom.z64"), "rb").read()
TEXT_START_VRAM = 0x80100000
TEXT_ROM = 0x1000
# .text runs to 0x801D41CC per glover.yaml
TEXT_END_VRAM = 0x801D41CC

LO_RANGE = (0x80106400, 0x80106600)
SPLIT = 0x8014E760

# function starts: every address targeted by a jal, plus the two we care about
words = {}
n = (TEXT_END_VRAM - TEXT_START_VRAM) // 4
for i in range(n):
    words[TEXT_START_VRAM + i * 4] = struct.unpack_from(">I", ROM, TEXT_ROM + i * 4)[0]

starts = set()
for va, w in words.items():
    if (w >> 26) == 3:  # jal
        starts.add(0x80000000 | ((w & 0x03FFFFFF) << 2))
starts = sorted(a for a in starts if TEXT_START_VRAM <= a < TEXT_END_VRAM)


def owner(va):
    i = bisect.bisect_right(starts, va) - 1
    return starts[i] if i >= 0 else None


LUI = 0x0F
hits = {}
pend = {}          # reg -> (hi_value, va)
for va in sorted(words):
    w = words[va]
    op = w >> 26
    rs = (w >> 21) & 31
    rt = (w >> 16) & 31
    imm = w & 0xFFFF
    if op == LUI:
        pend[rt] = (imm << 16, va)
        continue
    # addiu / lw / sw / lh / lhu / lb / lbu / sh / sb / lwc1 / swc1 / ldc1 / sdc1
    if op in (0x09, 0x23, 0x2B, 0x21, 0x25, 0x20, 0x24, 0x29, 0x28, 0x31, 0x39, 0x35, 0x3D):
        base = rs if op != 0x09 else rs
        if base in pend:
            hi, hva = pend[base]
            if hva == va - 4:          # strict adjacency
                addr = (hi + struct.unpack(">h", struct.pack(">H", imm))[0]) & 0xFFFFFFFF
                if LO_RANGE[0] <= addr < LO_RANGE[1]:
                    hits.setdefault(addr, set()).add(owner(va))
        # the destination of a load clobbers any pending hi in that reg
        if op not in (0x2B, 0x29, 0x28, 0x39, 0x3D) and rt in pend:
            del pend[rt]
    else:
        # be conservative: any other write to a reg drops its pending hi
        if op == 0 or op in (0x08, 0x0C, 0x0D, 0x0E, 0x0A, 0x0B, 0x0F):
            for r in list(pend):
                if r == rt or (op == 0 and r == ((w >> 11) & 31)):
                    del pend[r]

bad = 0
for addr in sorted(hits):
    side = "UPPER" if addr >= 0x80106548 else "lower"
    fns = sorted(f for f in hits[addr] if f)
    tags = []
    for f in fns:
        where = "below" if f < SPLIT else "at/above"
        tags.append("func_%08X(%s)" % (f, where))
    wrong = [f for f in fns if (f >= SPLIT) != (addr >= 0x80106548)
             and 0x8014A5C0 <= f < 0x8014F3F4]
    flag = "   <<< CROSSES" if wrong else ""
    if wrong:
        bad += 1
    print("D_%08X  %-5s  %s%s" % (addr, side, " ".join(tags), flag))
print()
print("in-TU references crossing the rodata boundary: %d" % bad)
