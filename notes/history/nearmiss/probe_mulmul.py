# Count every FP-multiply -> FP-multiply pair in the ROM's .text, split by
# whether a nop separates the two and whether the second multiply is a branch
# target (or the first sits in a branch delay slot). This is the measurement
# behind the pass-1b label amendment: if the period assembler flushed every
# multiply pair unconditionally, no pair anywhere is adjacent.
import struct, sys
import rabbitizer

ROM = open('.claude/worktrees/agent-acdfdb6d413ad4d34/baserom.z64','rb').read()

def region(lo, hi, label):
    off = lo - 0x80100000 + 0x1000
    n = (hi - lo) // 4
    words = [struct.unpack('>I', ROM[off+i*4:off+i*4+4])[0] for i in range(n)]
    ins = [rabbitizer.Instruction(w, lo+i*4) for i, w in enumerate(words)]
    # branch targets inside the region
    targets = set()
    for i, x in enumerate(ins):
        if not x.isValid():
            continue
        nm = x.getOpcodeName()
        if x.isBranch():
            try:
                t = x.getBranchVramGeneric()
            except Exception:
                t = None
            if t is not None:
                targets.add(t)
    def ismul(x):
        return x.isValid() and x.getOpcodeName() in ('mul.s', 'mul.d')
    def isnop(x):
        return x.getRaw() == 0
    def isbranch(x):
        return x.isValid() and (x.isBranch() or x.isJump())
    tab = {}
    for i in range(n):
        if not ismul(ins[i]):
            continue
        # next real instruction, skipping at most one nop
        for gap in (1, 2):
            j = i + gap
            if j >= n:
                break
            if gap == 2 and not isnop(ins[i+1]):
                break
            if ismul(ins[j]):
                va = lo + j*4
                boundary = (va in targets) or (i > 0 and isbranch(ins[i-1]))
                key = ('separated' if gap == 2 else 'adjacent',
                       'across a boundary' if boundary else 'straight-line')
                tab.setdefault(key, []).append(va)
                break
            if gap == 1 and not isnop(ins[i+1]):
                break
    print(f'--- {label} 0x{lo:08X}-0x{hi:08X}')
    for k in (('adjacent','straight-line'), ('adjacent','across a boundary'),
              ('separated','straight-line'), ('separated','across a boundary')):
        v = tab.get(k, [])
        print(f'  {k[0]:10s} {k[1]:18s} {len(v):4d}' +
              ('   ' + ' '.join(f'{a:08X}' for a in v[:12]) if v else ''))

region(0x801BB700, 0x801D3B60, 'SDK library region')
region(0x80100400, 0x801BB700, 'game code')
