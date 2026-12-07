#!/usr/bin/env python3
"""What stands behind a HOISTED FP multiply in the game's .text.

A multiply directly in front of a branch or jump whose delay slot is a nop is
a multiply the period assembler took out of that slot (tools/fixup_asm.py,
pass 0; 0 of 2889 game multiplies sit in a slot).  This lists, for every such
site, what follows the emptied slot:

    mul / br / nop / mul            the next multiply directly behind the slot
    mul / br / nop / nop / mul      ... with one more nop in front of it

and, for the second multiply, whether it was itself hoisted (it stands in
front of a branch with an empty slot) or is an ordinary instruction.

Run from the checkout:  python3 notes/code_80155B90/scan_mul_behind_hoist.py
"""
import struct

LO, HI = 0x8010C920, 0x801BB6A0
rom = open('baserom.z64', 'rb').read()


def w(a):
    return struct.unpack('>I', rom[a - 0x800FF000:a - 0x800FF000 + 4])[0]


def is_fmul(x):
    return (x >> 26) == 0x11 and ((x >> 21) & 0x1F) in (16, 17) and (x & 0x3F) == 2


def kind(x):
    """'j' unconditional jump, 'b' non-likely branch, 'bl' likely branch, None."""
    op = x >> 26
    if op in (2,):
        return 'j'
    if op == 3:
        return 'jal'
    if op == 0 and (x & 0x3F) in (8, 9):
        return 'jr'
    if op in (4, 5, 6, 7):
        return 'b'
    if op in (20, 21, 22, 23):
        return 'bl'
    if op == 1:
        rt = (x >> 16) & 0x1F
        return {0: 'b', 1: 'b', 2: 'bl', 3: 'bl'}.get(rt)
    if op == 0x11 and ((x >> 21) & 0x1F) == 8:
        return 'bl' if (x >> 17) & 1 else 'b'
    return None


def hoisted(a):
    """mul at a, a branch at a+4 with a nop in its slot."""
    return is_fmul(w(a)) and kind(w(a + 4)) is not None and w(a + 8) == 0


rows = {}
sites = []
for a in range(LO, HI - 20, 4):
    if not hoisted(a):
        continue
    k = kind(w(a + 4))
    if is_fmul(w(a + 12)):
        pad, b = 0, a + 12
    elif w(a + 12) == 0 and is_fmul(w(a + 16)):
        pad, b = 1, a + 16
    else:
        rows[(k, 'no multiply behind', '')] = rows.get((k, 'no multiply behind', ''), 0) + 1
        continue
    second = 'hoisted' if hoisted(b) else 'plain'
    key = (k, 'padded' if pad else 'NOT padded', second)
    rows[key] = rows.get(key, 0) + 1
    sites.append((a, k, pad, second))

print('branch  behind the emptied slot      second multiply   sites')
for key in sorted(rows):
    print('%-6s  %-28s %-16s %5d' % (key[0], key[1], key[2], rows[key]))
print()
for a, k, pad, second in sites:
    print('0x%08X  %-3s  %s  second %s' % (a, k, 'mul/br/nop/NOP/mul' if pad else 'mul/br/nop/mul', second))
