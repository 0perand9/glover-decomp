"""Opcode histogram, ROM vs built. A class that is systematically short or long
points at a type or prototype error rather than a local codegen difference."""
import re, sys, collections
import rabbitizer
rom=collections.Counter(); mine=collections.Counter()
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom[str(rabbitizer.Instruction(int(m.group(2),16))).split()[0]]+=1
b=open(sys.argv[1],'rb').read()
for i in range(len(b)//4):
    mine[str(rabbitizer.Instruction(int.from_bytes(b[4*i:4*i+4],'big'))).split()[0]]+=1
print(f"{'op':12s}{'ROM':>6s}{'MINE':>6s}{'diff':>7s}")
for op in sorted(set(rom)|set(mine), key=lambda o: -abs(rom[o]-mine[o])):
    d=mine[op]-rom[op]
    if abs(d)>=5: print(f"{op:12s}{rom[op]:6d}{mine[op]:6d}{d:+7d}")
print(f"\n{'TOTAL':12s}{sum(rom.values()):6d}{sum(mine.values()):6d}{sum(mine.values())-sum(rom.values()):+7d}")
