"""Classify the ALIGNED-but-different words: how many are harness artefacts
(literal pool, length-dependent branch targets) vs real code differences?"""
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
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/(.*)')
rom=[];txt=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16))); txt.append(m.group(3))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
POOL=re.compile(r'%(hi|lo)\(D_8010[78][0-9A-F]{3}|jtbl_')
c=collections.Counter()
for i,j,n in sm.get_matching_blocks():
    for k in range(n):
        rw=rom[i+k][1]; mw=mine[j+k]
        if rw==mw: c['exact']+=1; continue
        op=rw>>26
        if POOL.search(txt[i+k]): c['POOL (rodata placement)']+=1
        elif op in (2,3) or op in (1,4,5,6,7) or (op==17 and ((rw>>21)&31)==8):
            c['BRANCH (length-dependent)']+=1
        elif ((rw>>21)&31)==29 or ((mw>>21)&31)==29: c['FRAME']+=1
        else: c['REAL (registers/immediates)']+=1
tot=sum(c.values())
for k,v in c.most_common(): print(f"  {k:28s}{v:6d}  {v/tot*100:5.1f}%")
print(f"\n  aligned words total        {tot}")
real=c['REAL (registers/immediates)']
print(f"  genuinely wrong            {real}  ({real/tot*100:.1f}% of aligned)")
