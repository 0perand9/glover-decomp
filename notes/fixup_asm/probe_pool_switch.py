#!/usr/bin/env python
"""probe_pool_switch.py -- what GNU as adds when a pool entry's section switch stands
behind each kind of instruction.

tools/fixup_asm.py pass 2 replaces cc1's `li.s` / `li.d` with a pool entry written out
where the macro stood:

        <previous instruction>
        .rdata / .align 2 / $FPn: / .word ... / .text      <- the switch
        lui $at,%hi($FPn) / lwc1 ... [/ lwc1 ...]           <- the load

gas calls mips_emit_delays() on a section change (s_change_sec in gas/config/tc-mips.c,
read in binutils 2.46, the version the project's shell provides).  In reorder mode that
asks nops_for_insn() for the worst case over whatever might come next, emits that many
nops, and forgets the instruction history.  This script measures, with the project's own
assembler invocation (Makefile ASFLAGS_C; the Makefile's own cc1 -> fixup -> gas commands), how many words the
switch costs behind each instruction, at distance 0, 1 and 2 (that many plain `addu`
between the instruction and the switch), by .text SIZE -- objdump -d hides runs of zero
words unless given -z, which is how a first version of this table came out wrong.

Columns:
  switch     the entry in front of its load, as pass 2 writes it
  noreorder  the same inside a .set noreorder block
  behind     the entry written BEHIND its load (pass 2a); also says whether the object
             is byte-identical to the control's
  li.d       gas's own `li.d` macro in that position (as -G0, so it pools in .rodata
             the way a period assembler's own pool did): match_float_constant() switches
             subsegment without calling mips_emit_delays()
The control is the same code with the pool entry ahead of the function.

Run inside the project's nix-shell:   python notes/fixup_asm/probe_pool_switch.py [--sdk]
(--sdk measures the library objects' invocation, -march=mips2 -G 0, for comparison;
pass 2a does not touch that path.)
"""
import subprocess, sys, tempfile, os
SDK = '--sdk' in sys.argv
ARCH = ['-march=mips2', '-G', '0'] if SDK else ['-march=vr4300']
AS = ['mips-unknown-linux-gnu-as', '-EB'] + ARCH + ['-mabi=32', '-no-pad-sections', '-O1']
T = tempfile.mkdtemp()
ENTRY = '\t.rdata\n\t.align\t2\n$FP0:\n\t.word\t0x3F847AE1\n\t.word\t0x47AE147B\n\t.text\n'
LOAD = '\tlui\t$at,%hi($FP0)\n\tlwc1\t$f3,%lo($FP0)($at)\n\tlwc1\t$f2,%lo($FP0 + 0x4)($at)\n'
HEAD = '\t.text\n\t.align\t2\n\t.globl\tf\n\t.ent\tf\nf:\n'
TAIL = '\tmtc1\t$3,$f4\n\tj\t$31\n\t.end\tf\n'
def build(src, extra=()):
    p = os.path.join(T, 'x.s'); o = os.path.join(T, 'x.o'); b = os.path.join(T, 'x.bin')
    open(p, 'w').write(src)
    r = subprocess.run(AS + list(extra) + ['-o', o, p], capture_output=True, text=True)
    if r.returncode:
        return None, None
    subprocess.check_call(['mips-unknown-linux-gnu-objcopy', '-O', 'binary', '--only-section=.text', o, b])
    return open(b, 'rb').read(), open(o, 'rb').read()
TRIG = ['mfhi $3', 'mflo $3', 'mult $4,$5', 'div $0,$4,$5', 'c.lt.s $f0,$f2', 'mtc1 $3,$f4',
        'mfc1 $3,$f4', 'cfc1 $3,$31', 'ctc1 $3,$31', 'lwc1 $f4,0($4)', 'swc1 $f4,0($4)',
        'lw $3,0($4)', 'mul.s $f0,$f2,$f4', 'cvt.s.w $f0,$f2', 'addu $3,$4,$5']
print('assembler:', ' '.join(AS))
print('%-18s %-12s %-12s %-22s %s' % ('behind', 'switch', 'noreorder', 'behind its load', 'li.d'))
print('%-18s %-12s %-12s %-22s %s' % ('', 'd=0 1 2', 'd=0 1 2', 'd=0 1 2  object', 'd=0'))
for t in TRIG:
    cols = {'sw': [], 'nr': [], 'bh': []}
    same = True
    for d in (0, 1, 2):
        pre = '\t%s\n' % t + '\taddu\t$6,$6,$6\n' * d
        ctl, ctlo = build(ENTRY + HEAD + pre + LOAD + TAIL)
        a, _ = build(HEAD + pre + ENTRY + LOAD + TAIL)
        cols['sw'].append((len(a) - len(ctl)) // 4)
        c2, _ = build(ENTRY + HEAD + '\t.set\tnoreorder\n' + pre + LOAD + '\t.set\treorder\n' + TAIL)
        a, _ = build(HEAD + '\t.set\tnoreorder\n' + pre + ENTRY + LOAD + '\t.set\treorder\n' + TAIL)
        cols['nr'].append((len(a) - len(c2)) // 4)
        a, ao = build(HEAD + pre + LOAD + ENTRY + TAIL)
        cols['bh'].append((len(a) - len(ctl)) // 4)
        same = same and a == ctl
    ctl, _ = build(ENTRY + HEAD + '\t%s\n' % t + LOAD + TAIL)
    g, _ = build(HEAD + '\t%s\n\tli.d\t$f2,0.01\n' % t + TAIL, extra=() if SDK else ('-G0',))
    # gas's li.d is lui + ldc1 (2 words) where the explicit load is lui + lwc1 + lwc1 (3)
    li = 'n/a' if g is None else str((len(g) - (len(ctl) - 4)) // 4)
    f = lambda v: ' '.join('%d' % x for x in v)
    print('%-18s %-12s %-12s %-22s %s' % (t, '  ' + f(cols['sw']), '  ' + f(cols['nr']),
          '  ' + f(cols['bh']) + ('  same .text' if same else '  DIFFERS'), li))
