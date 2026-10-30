"""./w spoff -- rows that differ ONLY in a $sp displacement (stack-slot layout).

WHY: gcc 2.7 hands out stack slots for the function's locals in declaration
order, and wire.py declares every local once, in FIRST-SEEN order across
head+sections+tail.  So a slot swap (e.g. spD8/q48 at 0x48/0x58) is fixed by
reordering the first-seen declarations -- in whichever section mentions the
variable FIRST, not where it is used (2026-10-30: adding `Quat q48;` ahead of
spD8 in sec40's decls fixed sec42's 12 slot rows, +8 exact).  This lists every
such row with both offsets so the mapping ROM-slot -> our-slot is visible."""
import os, collections
M = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(M, 'viewer.py')).read()
exec(src[:src.index('rows=[]')])
import rabbitizer
pairs = collections.Counter()
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        for k in range(i2 - i1):
            a, w = rom[i1 + k]; mw = mine[j1 + k]
            if w != mw and (w >> 16) == (mw >> 16) and ((w >> 21) & 31) == 29:
                pairs[(w & 0xFFFF, mw & 0xFFFF)] += 1
                print('  %08X  %-34s | %s' % (a, rabbitizer.Instruction(w, vram=a).disassemble(),
                                             rabbitizer.Instruction(mw, vram=a).disassemble()))
print('ROM-slot -> our-slot:', ', '.join('0x%X->0x%X x%d' % (r, o, n) for (r, o), n in sorted(pairs.items())))
