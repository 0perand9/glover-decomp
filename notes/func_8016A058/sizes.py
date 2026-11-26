"""Per-case instruction-count comparison, in ROM address order.

ROM vs ours for each case body -- the coarse 'how much code is missing or
extra' view, to walk the binary top to bottom.
"""
import os,re,difflib,collections
SP,GP,AT=29,28,1
MEM={32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63}; IMMOP={8,9,10,11,12,13,14}
def key(w):
    op,rs,rt,imm=w>>26,(w>>21)&31,(w>>16)&31,w&0xFFFF
    if op==0: return (0,w&0x3F)
    if op==1: return (1,rt)
    if op in (2,3): return (op,)
    if op==15: return (15,)
    if op in (4,5,6,7): return (op,)
    if op==17: return (17,rs,0 if rs==8 else w&0x3F)
    if op in MEM: return (op,) if rs in (SP,GP,AT) else (op,imm)
    if op in IMMOP: return (op,) if rs in (SP,GP,AT) else (op,imm)
    return (op,imm)
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
R=[]
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ranges.txt')):
    p=line.split()
    if len(p)==4 and p[0]!='case(s)':
        try: R.append((p[0],int(p[1],16),int(p[2],16)))
        except ValueError: pass
R.append(('head',0x8016A058,0x8016A874)); R.append(('tail',0x80171480,0x80171924))
R.sort(key=lambda r:r[1])
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
nr=collections.Counter(); nm=collections.Counter(); ex=collections.Counter()
def owner(a):
    for n,lo,hi in R:
        if lo<=a<hi: return n
    return '?'
for tag,i1,i2,j1,j2 in sm.get_opcodes():
    anchor = rom[i1][0] if i1<len(rom) else rom[-1][0]
    o=owner(anchor)
    for i in range(i1,min(i2,len(rom))): nr[owner(rom[i][0])]+=1
    nm[o]+=(j2-j1)
    if tag=='equal':
        for k in range(i2-i1):
            if rom[i1+k][1]==mine[j1+k]: ex[owner(rom[i1+k][0])]+=1
print(f"{'case':8s}{'ROM':>6s}{'exact':>7s}{'pct':>6s}")
for n,lo,hi in R:
    if not nr[n]: continue
    d=nm[n]-nr[n]
    flag='' if abs(d)<=2 else ('  <<<' if abs(d)>=10 else '  <')
    print(f"{n:8s}{nr[n]:6d}{ex[n]:7d}{ex[n]/nr[n]*100:5.0f}%{flag}")
print(f"\n{'TOTAL':8s}{sum(nr.values()):6d}{sum(nm.values()):6d}{sum(nm.values())-sum(nr.values()):+6d}{sum(ex.values()):7d}")
