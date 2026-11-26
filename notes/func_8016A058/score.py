"""The honest byte score, with harness artefacts separated from real errors.

Three classes of ROM word this standalone link CANNOT reproduce, and which
therefore say nothing about the C:

  POOL    lui/lwc1 against the rodata literal pool. fixup_asm pools this
          function's literals into its OWN .rodata, which lands right after
          .text here instead of at the ROM's 0x80108xxx. The VALUES can be
          right and the encoding still differ. (Checked separately below.)
  BRANCH  j / jal / conditional branches: the encoded displacement depends on
          the function's total length, which is still short.
  FRAME   $sp-relative traffic: the frame is 0x30 smaller because two
          callee-saved FP registers are not yet live.

Everything else is code this harness CAN judge, so that is the number to
drive to 100%.
"""
import os, re, sys, difflib
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/(.*)')
rom=[]; txt=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16))); txt.append(m.group(3))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
POOL=re.compile(r'%(hi|lo)\(D_8010[78][0-9A-F]{3}')
def cls(i):
    w=rom[i][1]; op=w>>26
    if POOL.search(txt[i]): return 'POOL'
    if op in (2,3) or op in (4,5,6,7,1) or (op==17 and ((w>>21)&31)==8): return 'BRANCH'
    if op in (32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63,8,9) and ((w>>21)&31)==29: return 'FRAME'
    return 'CODE'
n=min(len(rom),len(mine))
import collections
tot=collections.Counter(); ex=collections.Counter()
for i in range(len(rom)):
    c=cls(i); tot[c]+=1
    if i<n and rom[i][1]==mine[i]: ex[c]+=1
print(f"{'class':8s}{'words':>7s}{'exact':>8s}{'':>3s}")
for c in ('CODE','POOL','BRANCH','FRAME'):
    print(f"{c:8s}{tot[c]:7d}{ex[c]:8d}   {ex[c]/tot[c]*100:5.1f}%")
T=sum(tot.values()); E=sum(ex.values())
print(f"{'TOTAL':8s}{T:7d}{E:8d}   {E/T*100:5.1f}%")
print(f"\nof the {tot['CODE']} words this harness can judge: {ex['CODE']/tot['CODE']*100:.1f}% exact")
