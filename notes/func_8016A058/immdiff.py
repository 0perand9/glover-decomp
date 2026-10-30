"""./w imm -- aligned rows whose opcode AND register fields match but whose
16-bit immediate differs (excluding branches and $sp slots).

WHY: such a row is never register allocation -- it is a wrong constant,
field offset, or global (exactly the class the old "pool" bucket hid:
D_801FAA90 unk01A/unk036 mixups, the +-0.2f swap).  Scheduling shifts can
also produce them (same-shape loads of neighbouring fields swapped), so read
each against the source before changing anything."""
import os
M = os.path.dirname(os.path.abspath(__file__))
src = open(os.path.join(M, 'viewer.py')).read()
exec(src[:src.index('rows=[]')])
import rabbitizer
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag in ('equal', 'replace'):
        for k in range(min(i2 - i1, j2 - j1)):
            a, w = rom[i1 + k]; mw = mine[j1 + k]
            if (w != mw and (w >> 16) == (mw >> 16) and not isbr(w) and ((w >> 21) & 31) != 29
                    and (w >> 26) not in (0, 1, 17)):   # I-type only: R/COP1 low bits are regs
                print('  %08X  %-36s | %s' % (a, rabbitizer.Instruction(w, vram=a).disassemble(),
                                             rabbitizer.Instruction(mw, vram=a).disassemble()))
