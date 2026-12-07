#!/usr/bin/env python3
"""Where the labels stand at the nineteen `mul / B / nop / nop / mul` sites.

For tools/fixup_asm.py's pass 0c (the pad behind an emptied bc1fl slot) and
pass 0d (the pad behind a multiply hoisted out of a `j`).  The other scans
(notes/code_80155B90/scan_mul_behind_hoist.py,
notes/code_80112830/scan_mul_jump_slot.py) count the sites; this one says, for
each, which of the two words behind the emptied slot a branch or jump in the
game's .text lands on, and what the second multiply is:

    b-4   mul A        hoisted out of B's slot
    b     B            bc1fl, or j
    b+4   nop          the emptied slot
    b+8   nop          the pad                   <- `->pad`
    b+12  mul B2       the second multiply       <- `->mul`
    b+16  ...          `second`: `plain`, or the branch it was hoisted in
                       front of when b+20 is a nop

Run from the checkout root:  python3 notes/staged/scan_pad_targets.py
"""
import struct

LO, HI = 0x8010C920, 0x801BB6A0          # the game's own .text
rom = open('baserom.z64', 'rb').read()


def w(a):
    return struct.unpack('>I', rom[a - 0x800FF000:a - 0x800FF000 + 4])[0]


def is_fmul(x):
    return (x >> 26) == 0x11 and ((x >> 21) & 0x1F) in (16, 17) and (x & 0x3F) == 2


def kind(x):
    op = x >> 26
    if op == 2:
        return 'j'
    if op == 3:
        return 'jal'
    if op == 0 and (x & 0x3F) in (8, 9):
        return 'jr'
    if op == 4 and ((x >> 16) & 0x3FF) == 0:
        return 'b'
    if op in (4, 5, 6, 7):
        return 'bcond'
    if op in (20, 21, 22, 23):
        return 'bcondl'
    if op == 1:
        return {0: 'bcond', 1: 'bcond', 2: 'bcondl', 3: 'bcondl'}.get((x >> 16) & 0x1F)
    if op == 0x11 and ((x >> 21) & 0x1F) == 8:
        tf = 't' if (x >> 16) & 1 else 'f'
        return 'bc1%sl' % tf if (x >> 17) & 1 else 'bc1%s' % tf
    return None


def target(a, x):
    k = kind(x)
    if k in ('j', 'jal'):
        return ((a + 4) & 0xF0000000) | ((x & 0x03FFFFFF) << 2)
    if k and k != 'jr':
        off = x & 0xFFFF
        if off & 0x8000:
            off -= 0x10000
        return a + 4 + off * 4
    return None


targets = {}
for a in range(LO, HI, 4):
    t = target(a, w(a))
    if t is not None and kind(w(a)) != 'jal':
        targets.setdefault(t, []).append(a)

print('branch   at          ->pad  ->mul  second')
tot = {}
for b in range(LO + 4, HI - 24, 4):
    k = kind(w(b))
    if k is None or not is_fmul(w(b - 4)) or w(b + 4) != 0:
        continue
    if not (w(b + 8) == 0 and is_fmul(w(b + 12))):
        continue
    k2 = kind(w(b + 16))
    second = k2 if (k2 and w(b + 20) == 0) else 'plain'
    npad, nmul = len(targets.get(b + 8, [])), len(targets.get(b + 12, []))
    print('%-8s 0x%08X  %5d  %5d  %s' % (k, b, npad, nmul, second))
    key = (k, second)
    t = tot.setdefault(key, [0, 0, 0, 0])
    t[0] += 1
    t[1] += 1 if npad else 0
    t[2] += 1 if nmul else 0
    t[3] += 1 if not npad and not nmul else 0
print()
print('branch   second   sites  pad is a target  mul is a target  neither')
for (k, s), t in sorted(tot.items()):
    print('%-8s %-8s %5d  %15d  %15d  %7d' % (k, s, t[0], t[1], t[2], t[3]))
