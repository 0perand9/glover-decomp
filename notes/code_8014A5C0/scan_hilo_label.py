#!/usr/bin/env python3
"""Where does the game's assembler put a HI/LO hazard nop relative to a label?

MIPS I-III: a mult/multu/div/divu must not come within two instructions of an
mfhi/mflo.  The game's assembler padded the window with nops (GNU as
-march=vr4300 does the same).  This scans the game's .text for every padded
writer (a nop directly in front of a HI/LO writer, with an mfhi/mflo inside
the window on the fall-through path) and asks, for each, where branches into
that spot land: on the NOP, or on the WRITER behind it.

GNU as lands them on the writer: it emits the nops and then moves any label
at that position past them (tc-mips.c, mips_move_text_labels).  An assembler
that pads when it reaches the writer leaves the label in front of the nops.

usage: scan_hilo_label.py [baserom.z64]
"""
import struct, sys

ROM = sys.argv[1] if len(sys.argv) > 1 else 'baserom.z64'
LO, HI = 0x8010C920, 0x801BB6A0          # the game's own .text
rom = open(ROM, 'rb').read()
off = lambda v: v - 0x80100000 + 0x1000
word = lambda v: struct.unpack('>I', rom[off(v):off(v) + 4])[0]

def is_writer(w):                         # mult multu div divu (SPECIAL 0x18..0x1B)
    return (w >> 26) == 0 and (w & 0x3F) in (0x18, 0x19, 0x1A, 0x1B) and (w & 0xFFC0) == 0
def is_reader(w):                         # mfhi mflo
    return (w >> 26) == 0 and (w & 0x3F) in (0x10, 0x12) and (w & 0x03FF07C0) == 0

targets = {}
for a in range(LO, HI, 4):
    w = word(a); op = w >> 26
    t = None
    if op in (2, 3):                                   # j / jal
        t = (a & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
    elif op in (4, 5, 6, 7, 20, 21, 22, 23) or (op == 1 and ((w >> 16) & 0x1F) in (0, 1, 2, 3, 16, 17, 18, 19)) \
            or (op == 17 and ((w >> 21) & 0x1F) == 8):  # b*, b*l, regimm, bc1*
        t = a + 4 + (struct.unpack('>h', struct.pack('>H', w & 0xFFFF))[0] << 2)
    if t is not None and LO <= t < HI:
        targets.setdefault(t, []).append(a)

rows = []
for a in range(LO + 12, HI, 4):
    if not is_writer(word(a)):
        continue
    # nops directly in front of the writer
    n = 0
    while word(a - 4 * (n + 1)) == 0:
        n += 1
    if n == 0:
        # an unpadded writer that is itself a branch target, with a reader in
        # the window on the fall-through path, would be the counter-example
        if a in targets and (is_reader(word(a - 4)) or is_reader(word(a - 8))):
            rows.append((a, 'UNPADDED', 0, len(targets[a]), 0))
        continue
    first_nop = a - 4 * n
    # is there a reader inside the window that the nops close?
    rd = [k for k in (1, 2) if is_reader(word(first_nop - 4 * k))]
    if not rd:
        continue                                        # a delay-slot nop or unrelated
    on_nop = sum(len(targets.get(first_nop + 4 * k, [])) for k in range(n))
    on_wr = len(targets.get(a, []))
    rows.append((a, 'padded', n, on_wr, on_nop))

print('writer      state    nops  branches->writer  branches->nop')
for a, st, n, w_, n_ in rows:
    if w_ or n_:
        print('0x%08X  %-8s %4d  %16d  %13d' % (a, st, n, w_, n_))
pad = [r for r in rows if r[1] == 'padded']
print()
print('padded HI/LO writers (reader in the window on the fall-through path): %d' % len(pad))
print('  ...that are reached by a branch at all:                             %d' % sum(1 for r in pad if r[3] or r[4]))
print('  ...branch lands on the nop:                                         %d' % sum(1 for r in pad if r[4]))
print('  ...branch lands on the writer, past the nop:                        %d' % sum(1 for r in pad if r[3]))
print('unpadded writers at a branch target with a reader in the window:      %d' % sum(1 for r in rows if r[1] == 'UNPADDED'))
