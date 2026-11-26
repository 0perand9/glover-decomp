"""addrscan.py -- which addresses the ROM forms from which others.

    python addrscan.py LO HI [--all]

Scans the game's and libraries' .text (0x8010C920..0x801D4200) linearly and
tracks, per register, an address built by `lui` + `addiu`/`ori` (an "la").
Reports every place where a register holding such an address B is then used
with a NON-ZERO displacement k -- as `k($reg)` in a load/store or as
`addiu $r2,$reg,k` -- and either B or B+k lies in [LO, HI).  That is the
evidence class src/code_8011AB30.c's header uses: cse's use_related_value can
only relate two addresses that share a symbol base, so B and B+k are one
object.  With --all, zero-displacement uses through an la register and
plain `lui`/%lo accesses are listed too (they show what is touched, and how,
but tie nothing together).

The scan is linear, not a control-flow analysis: register state is dropped at
`jr $ra` and, for caller-saved registers, at every `jal`/`jalr`; a branch
target can still inherit a stale register.  Every line prints the address of
the la and of the use so it can be checked by reading the code.
"""
import struct, sys

import os
ROM = os.path.join(os.path.dirname(os.path.abspath(__file__)), '..', '..', 'baserom.z64')
BASE = 0x800FF000
TLO, THI = 0x8010C920, 0x801D4200
REG = ['zero', 'at', 'v0', 'v1', 'a0', 'a1', 'a2', 'a3', 't0', 't1', 't2', 't3', 't4', 't5', 't6', 't7',
       's0', 's1', 's2', 's3', 's4', 's5', 's6', 's7', 't8', 't9', 'k0', 'k1', 'gp', 'sp', 'fp', 'ra']
LOADS = {32: 'lb', 33: 'lh', 34: 'lwl', 35: 'lw', 36: 'lbu', 37: 'lhu', 38: 'lwr', 49: 'lwc1', 53: 'ldc1'}
STORES = {40: 'sb', 41: 'sh', 42: 'swl', 43: 'sw', 46: 'swr', 57: 'swc1', 61: 'sdc1'}
CALLER = [1, 2, 3, 4, 5, 6, 7, 8, 9, 10, 11, 12, 13, 14, 15, 24, 25, 31]


def s16(x):
    return x - 0x10000 if x & 0x8000 else x


def scan(lo, hi, show_all=False):
    rom = open(ROM, 'rb').read()
    n = (THI - TLO) // 4
    ws = struct.unpack('>%dI' % n, rom[TLO - BASE:THI - BASE])
    st = {}          # reg -> (kind, value, where)   kind: 'hi' | 'la' | 'der'
    out = []
    pending_clear = None
    for i, w in enumerate(ws):
        pc = TLO + 4 * i
        op = w >> 26; rs = (w >> 21) & 31; rt = (w >> 16) & 31; rd = (w >> 11) & 31; imm = w & 0xFFFF
        fn = w & 0x3F
        do_clear = pending_clear; pending_clear = None
        if op == 15:                                   # lui
            st[rt] = ('hi', (imm << 16) & 0xFFFFFFFF, pc)
        elif op in (9, 13) and rs in st:               # addiu / ori
            k, v, wh = st[rs]
            if k == 'hi':
                nv = (v + s16(imm)) & 0xFFFFFFFF if op == 9 else v | imm
                st[rt] = ('la', nv, pc)
            else:
                d = s16(imm)
                nv = (v + d) & 0xFFFFFFFF
                if d != 0 and (lo <= v < hi or lo <= nv < hi):
                    out.append((pc, 'addiu $%s,$%s,%+#x' % (REG[rt], REG[rs], d), v, nv, wh, 'REL'))
                st[rt] = ('der', nv, pc) if rt != rs or True else st[rt]
        elif op in LOADS or op in STORES:
            nm = LOADS.get(op) or STORES.get(op)
            if rs in st:
                k, v, wh = st[rs]
                d = s16(imm)
                ea = (v + d) & 0xFFFFFFFF
                if k == 'hi':
                    if show_all and lo <= ea < hi:
                        out.append((pc, '%s %%lo($%s)' % (nm, REG[rs]), ea, ea, wh, 'abs'))
                else:
                    if d != 0 and (lo <= v < hi or lo <= ea < hi):
                        out.append((pc, '%s %#x($%s)' % (nm, d, REG[rs]), v, ea, wh, 'REL'))
                    elif show_all and lo <= ea < hi:
                        out.append((pc, '%s 0($%s)' % (nm, REG[rs]), v, ea, wh, 'la0'))
            if op in LOADS and op < 49:
                st.pop(rt, None)
        elif op == 0 and fn == 0x21 and rt == 0 and rs in st and rd != 0:    # move (addu rd,rs,zero)
            st[rd] = st[rs]
        elif op == 0 and fn == 0x25 and rt == 0 and rs in st and rd != 0:    # move (or rd,rs,zero)
            st[rd] = st[rs]
        elif op == 0 and fn == 8:                      # jr
            if rs == 31:
                pending_clear = 'all'
        elif op == 3 or (op == 0 and fn == 9):         # jal / jalr
            pending_clear = 'caller'
        else:
            # anything else that writes a GPR kills what we know about it
            if op == 0 and rd != 0:
                st.pop(rd, None)
            elif op in (8, 10, 11, 12, 14) and rt != 0:
                st.pop(rt, None)
            elif op == 0x11 and rs in (0, 2):          # mfc1 / cfc1
                st.pop(rt, None)
        if do_clear == 'all':
            st.clear()
        elif do_clear == 'caller':
            for r in CALLER:
                st.pop(r, None)
    return out


if __name__ == '__main__':
    lo = int(sys.argv[1], 16); hi = int(sys.argv[2], 16)
    res = scan(lo, hi, '--all' in sys.argv)
    for pc, txt, b, ea, wh, kind in res:
        if kind == 'REL':
            print('%08X  %-26s base %08X (la at %08X) -> %08X' % (pc, txt, b, wh, ea))
        else:
            print('%08X  %-26s %s %08X' % (pc, txt, kind, ea))
    print('%d lines' % len(res))
