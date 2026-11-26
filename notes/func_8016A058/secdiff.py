"""Compare a compiled candidate against a ROM address range by SEMANTICS.

Register assignment, frame layout and the prologue's .mask/.fmask are emergent
properties of the WHOLE function -- gcc counts every callee-saved register any
part of the body touches -- so a section probe gets them wrong by construction.
This scores only what is stable in isolation: opcode sequence, control-flow
shape, struct offsets and immediate constants, with register numbers dropped
and frame traffic filtered from both sides.

    TMPD=<dir> secdiff.py <func.s> [startAddr endAddr]
"""
import sys, os, re, difflib
import rabbitizer

SP, GP, AT = 29, 28, 1
MEM   = {32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63}
IMMOP = {8,9,10,11,12,13,14}

def is_frame(w):
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op in (8, 9) and rs == SP and rt == SP:     return True   # addiu $sp,$sp,N
    if op in MEM and rs == SP and not (8 <= rt <= 15): return True
    return False

def key(w):
    """Semantic fingerprint. Offsets against a pointer are struct fields and are
    kept; offsets against $sp are frame layout and are dropped. Branch and jump
    targets are dropped -- they shift with any length error upstream."""
    op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
    if op == 0:            return (0, w & 0x3F)          # SPECIAL: funct
    if op == 1:            return (1, rt)                # REGIMM: condition
    if op in (2, 3):       return (op,)                  # j / jal
    if op == 15:           return (15,)                  # lui (%hi)
    if op in (4, 5, 6, 7): return (op,)                  # branches
    if op == 17:                                         # COP1
        return (17, rs, 0 if rs == 8 else w & 0x3F)
    if op in MEM:   return (op,) if rs in (SP, GP, AT) else (op, imm)
    if op in IMMOP: return (op,) if rs in (SP, GP, AT) else (op, imm)
    return (op, imm)

def load(path, lo, hi):
    pat = re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
    out, vram = [], None
    for l in open(path):
        m = pat.search(l)
        if not m: continue
        a = int(m.group(1), 16)
        if not (lo <= a < hi): continue
        if vram is None: vram = a
        out.append((a, int(m.group(2), 16)))
    return out, vram

asmfile = sys.argv[1]
lo = int(sys.argv[2], 16) if len(sys.argv) > 2 else 0
hi = int(sys.argv[3], 16) if len(sys.argv) > 3 else 0xFFFFFFFF
rom, vram = load(asmfile, lo, hi)
blob = open(os.path.join(os.environ['TMPD'], 'y.bin'), 'rb').read()
mine = [int.from_bytes(blob[4*i:4*i+4], 'big') for i in range(len(blob)//4)]

romf  = [(a, w) for a, w in rom if not is_frame(w) and w != 0x03E00008]
minef = [w for w in mine if not is_frame(w) and w != 0x03E00008]
A = [key(w) for _, w in romf]
B = [key(w) for w in minef]

def dis(w, va=0): return str(rabbitizer.Instruction(w, vram=va))
sm = difflib.SequenceMatcher(None, A, B, autojunk=False)
eq = sum(i2 - i1 for t, i1, i2, _, _ in sm.get_opcodes() if t == 'equal')
print(f"schema {eq}/{len(A)}   "
      f"(target {len(rom)} insn, {len(A)} after frame filter; built {len(mine)}/{len(B)})")
if os.environ.get('QUIET'): sys.exit()
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal': continue
    at = romf[i1][0] if i1 < len(romf) else 0
    print(f"--- {tag} ROM[{i1}:{i2}] @ {at:08X}   MINE[{j1}:{j2}]")
    for i in range(i1, min(i2, i1 + 12)):
        print(f"    ROM  {romf[i][0]:08X} {romf[i][1]:08X}  {dis(romf[i][1], romf[i][0])}")
    if i2 - i1 > 12: print(f"    ... +{i2-i1-12} more")
    for j in range(j1, min(j2, j1 + 12)):
        print(f"    MINE           {minef[j]:08X}  {dis(minef[j])}")
    if j2 - j1 > 12: print(f"    ... +{j2-j1-12} more")
