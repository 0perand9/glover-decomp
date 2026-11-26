"""Per-case byte agreement, split into three nested questions:

  shape   same opcode+format, registers and immediates ignored
  regs    same opcode AND same register fields (immediates still ignored)
  exact   every bit

`shape` high but `regs` low  -> instruction selection is right, allocation is not.
`regs` high but `exact` low  -> allocation is right, a constant/offset is wrong.
Both low                     -> the body itself is still wrong; fix that first.
"""
import os, re, sys
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
RANGES=[]
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ranges.txt')):
    p=line.split()
    if len(p)==4 and p[0]!='case(s)':
        try: RANGES.append((p[0], int(p[1],16), int(p[2],16)))
        except ValueError: pass
RANGES.append(('head',0x8016A058,0x8016A874))
RANGES.append(('tail',0x80171480,0x80171924))
def shape(w):  return w & 0xFC000000 if (w>>26) else (w & 0xFC00003F)
def regs(w):
    op=w>>26
    if op==0: return w & 0xFFFFFFC0 | (w & 0x3F)   # SPECIAL: keep rs/rt/rd+funct
    return w & 0xFFFF0000                          # keep op+rs+rt, drop imm
def owner(a):
    for n,lo,hi in RANGES:
        if lo<=a<hi: return n
    return '?'
import collections
tot=collections.Counter(); sh=collections.Counter(); rg=collections.Counter(); ex=collections.Counter()
n=min(len(rom),len(mine))
for i in range(n):
    o=owner(rom[i][0]); tot[o]+=1
    if shape(rom[i][1])==shape(mine[i]): sh[o]+=1
    if regs(rom[i][1])==regs(mine[i]):   rg[o]+=1
    if rom[i][1]==mine[i]:               ex[o]+=1
print(f"{'case':8s}{'words':>6s}{'shape':>8s}{'regs':>8s}{'exact':>8s}")
for o in sorted(tot, key=lambda k:-tot[k]):
    if tot[o]<20: continue
    print(f"{o:8s}{tot[o]:6d}{sh[o]/tot[o]*100:7.0f}%{rg[o]/tot[o]*100:7.0f}%{ex[o]/tot[o]*100:7.0f}%")
T=sum(tot.values())
print(f"\n{'ALL':8s}{T:6d}{sum(sh.values())/T*100:7.1f}%{sum(rg.values())/T*100:7.1f}%{sum(ex.values())/T*100:7.1f}%")
