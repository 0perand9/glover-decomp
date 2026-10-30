"""./w pool -- rodata-pool audit for func_8016A058.

WHAT: links the candidate exactly like bytes.sh (.rodata pinned at the ROM's
pool start 0x80107B90), then
  (1) aligns our .rodata words against the ROM's 0x80107B90..0x801081DC with an
      LCS and prints every non-equal run (jump-table words, which hold code
      addresses 0x80xxxxxx, compare as 'JT' so a shifted case body does not
      show up as a pool defect), and
  (2) lists every text row the viewer classes 'pool' (same opcode+registers,
      different 16-bit immediate) with both disassemblies.

WHY: the pool is assembler-built in first-use order with no dedup (see
tools/fixup_asm.py pass 2), so its byte image IS a transcript of the order
and VALUE of every float literal the C emits.  An 'insert' run = we emit a
literal the ROM does not (usually a missing CSE / wrong control structure),
a 'replace' run = a wrong constant VALUE (five such bugs were found this
way on 2026-10-30: sec09 0.75 vs 1.05/1.4/1.1, sec02 0.75 vs 0.15, tail 0.5
vs -14.25/-7.0/-15.0/0.8).  Since the pool now links at the ROM address,
'pool'-class text rows are NO LONGER a harness artefact: they are wrong
struct offsets (D_801FAA90 unk01A/unk036 mixups), swapped constants, or
genuine scheduling differences.
"""
import os, difflib
import rabbitizer
T = os.environ['TMPD']
M = os.path.dirname(os.path.abspath(__file__))
os.system("mips-unknown-linux-gnu-objcopy -O binary --only-section=.rodata %s/y.elf %s/ro.bin" % (T, T))
ro = open(T + '/ro.bin', 'rb').read()
rom = open(os.path.join(M, '../../baserom.z64'), 'rb').read()
B, E = 0x80107B90, 0x801081DC          # this function's pool in the ROM
base = B - 0x800FF000                   # rodata LROM = vram - 0x800FF000
A = [rom[base + o:base + o + 4].hex() for o in range(0, E - B, 4)]
Bw = [ro[o:o + 4].hex() for o in range(0, len(ro), 4)]
jt = lambda w: 'JT' if w.startswith('80') else w
sm = difflib.SequenceMatcher(None, [jt(a) for a in A], [jt(b) for b in Bw], autojunk=False)
bad = 0
print('pool: ROM 0x%X bytes, ours 0x%X bytes' % (E - B, len(ro)))
for t, i1, i2, j1, j2 in sm.get_opcodes():
    if t != 'equal':
        bad += 1
        print('  %-7s ROM %08X %s  ->  ours %08X %s' % (t, B + 4 * i1, A[i1:i2], B + 4 * j1, Bw[j1:j2]))
print('  %d pool runs differ' % bad)
# (2) the 'pool'-class text rows, via viewer.py's own aligner/classifier
src = open(os.path.join(M, 'viewer.py')).read()
exec(src[:src.index('rows=[]')])
print('pool-class text rows:')
for tag, i1, i2, j1, j2 in sm.get_opcodes():
    if tag == 'equal':
        for k in range(i2 - i1):
            a, w = rom[i1 + k]; mw = mine[j1 + k]
            if klass(w, mw) == 'pool':
                print('  %08X  %-36s | %s' % (a, rabbitizer.Instruction(w, vram=a).disassemble(),
                                             rabbitizer.Instruction(mw, vram=a).disassemble()))
