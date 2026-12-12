#!/usr/bin/env python3
"""Segment-aligned diff for one function: ROM vs a built .bin.

Usage: segdiff.py <built.bin> <vram_hex> [seg_index ...]
Splits both streams at every jal (after its delay slot) and prints each
segment aligned at its own start, so a length error in one segment does not
smear every later one.
"""
import os, struct, sys
import rabbitizer

rom = open(os.environ.get('BASEROM', 'baserom.z64'), 'rb').read()
built = open(sys.argv[1], 'rb').read()
vram = int(sys.argv[2], 16)
want_segs = set(int(a) for a in sys.argv[3:]) if len(sys.argv) > 3 else None

off = vram - 0x80100000 + 0x1000
tn = 0
while True:
    w = struct.unpack('>I', rom[off + tn * 4:off + tn * 4 + 4])[0]
    tn += 1
    if w == 0x03E00008:
        tn += 1
        break
tgt = [struct.unpack('>I', rom[off + i * 4:off + i * 4 + 4])[0] for i in range(tn)]
got = [struct.unpack('>I', built[i * 4:i * 4 + 4])[0] for i in range(len(built) // 4)]


def segs(ws):
    out, start = [], 0
    for k, w in enumerate(ws):
        if (w >> 26) == 3:
            out.append((start, min(k + 2, len(ws))))
            start = min(k + 2, len(ws))
    if start < len(ws):
        out.append((start, len(ws)))
    return out


def dis(v, va):
    ins = rabbitizer.Instruction(v, va)
    return ins.disassemble(None, 0) if ins.isValid() else f".word 0x{v:08X}"


RELOCS = set()
try:
    for _ln in open(os.path.join(os.path.dirname(sys.argv[1]), 'relocs.txt')):
        _ln = _ln.strip()
        if _ln:
            RELOCS.add(int(_ln, 16) // 4)
except OSError:
    pass


def reloc_ok(i, t, g):
    """A relocated word holds a placeholder before linking: compare only the
    fields cc1 chose -- opcode, plus registers for anything but a jump."""
    if i not in RELOCS:
        return False
    if (t >> 26) in (2, 3):
        return (g >> 26) == (t >> 26)
    return (t >> 16) == (g >> 16)


ts, gs = segs(tgt), segs(got)
print(f"target {len(tgt)} insn in {len(ts)} segs; built {len(got)} in {len(gs)}")
for si, (a, b) in enumerate(ts):
    if si >= len(gs):
        print(f"seg {si}: MISSING in built")
        continue
    ga, gb = gs[si]
    tl, gl = b - a, gb - ga
    m = sum(1 for k in range(min(tl, gl))
            if tgt[a + k] == got[ga + k] or reloc_ok(ga + k, tgt[a + k], got[ga + k]))
    flag = '' if (m == tl and tl == gl) else '  <-- DIFF'
    print(f"\nseg {si:2d}  {vram + a * 4:08X}  target {tl:4d}  built {gl:4d}  matched {m:4d}{flag}")
    if want_segs is not None and si not in want_segs:
        continue
    if m == tl and tl == gl:
        continue
    for k in range(max(tl, gl)):
        tv = tgt[a + k] if k < tl else None
        gv = got[ga + k] if k < gl else None
        va = vram + (a + k) * 4
        same = tv is not None and gv is not None and tv == gv
        soft = (not same and tv is not None and gv is not None
                and reloc_ok(ga + k, tv, gv))
        tag = '  ' if same else ('~r' if soft else '!!')
        ts_ = f"{tv:08X} {dis(tv, va):34s}" if tv is not None else " " * 43
        gs_ = f"{gv:08X} {dis(gv, va)}" if gv is not None else ""
        print(f"  {tag} {va:08X}  {ts_} | {gs_}")
