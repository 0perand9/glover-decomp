"""Three nested measurements, so the frame-size offset does not hide the rest.

  exact        every bit equal -- this is what `make verify` sees
  mod-frame    equal after normalising the displacement of any $sp-relative
               load/store (the frame is 0x30 bigger in the ROM, which shifts
               every local and every saved register by a constant)
  mod-frame+hl equal after also masking the 16-bit field of lui/addiu/ori,
               which carry %hi/%lo of symbols that are parked at fake
               addresses in this standalone link
"""
import os, re, sys
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append(int(m.group(2),16))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
MEM={32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63}
def norm_sp(w):
    op,rs=w>>26,(w>>21)&31
    if op in MEM and rs==29: return w & 0xFFFF0000
    if op in (8,9) and rs==29: return w & 0xFFFF0000
    return w
def norm_hl(w):
    op=w>>26
    if op in (15,9,13): return w & 0xFFFF0000
    return norm_sp(w)
n=min(len(rom),len(mine))
e1=sum(1 for i in range(n) if rom[i]==mine[i])
e2=sum(1 for i in range(n) if norm_sp(rom[i])==norm_sp(mine[i]))
e3=sum(1 for i in range(n) if norm_hl(rom[i])==norm_hl(mine[i]))
t=len(rom)
print(f"exact          {e1:5d}/{t}  {e1/t*100:5.1f}%")
print(f"mod-frame      {e2:5d}/{t}  {e2/t*100:5.1f}%")
print(f"mod-frame+hilo {e3:5d}/{t}  {e3/t*100:5.1f}%")
print(f"(built {len(mine)} words vs {t})")
