"""swaps.py -- find blocks we EMIT in one place that the ROM has in another.
An INS cluster whose instruction multiset matches a DEL cluster elsewhere is a
swapped if/else arm: flip the test's polarity to reorder the arms."""
import os,re,difflib,sys
import rabbitizer
sys.path.insert(0,os.path.dirname(os.path.abspath(__file__)))
import schema
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[schema.key(w) for _,w in rom]; B=[schema.key(w) for w in mine]
ins=[];dele=[]
for tag,i1,i2,j1,j2 in difflib.SequenceMatcher(None,A,B,autojunk=False).get_opcodes():
    if tag=='equal': continue
    a=rom[i1][0] if i1<len(rom) else rom[-1][0]
    if j2-j1>=3 and i2-i1==0: ins.append((a,tuple(B[j1:j2]),j1,j2))
    if i2-i1>=3 and j2-j1==0: dele.append((a,tuple(A[i1:i2]),i1,i2))
print(f"{len(ins)} insert clusters, {len(dele)} delete clusters (>=3)\n")
hits=[]
for ai,ki,j1,j2 in ins:
    for ad,kd,i1,i2 in dele:
        if ai==ad: continue
        sm=difflib.SequenceMatcher(None,ki,kd,autojunk=False).ratio()
        if sm>=0.70: hits.append((sm,ai,ad,len(ki),len(kd)))
hits.sort(reverse=True)
seen=set()
for sm,ai,ad,ni,nd in hits:
    if ai in seen: continue
    seen.add(ai)
    d='LATER' if ad>ai else 'EARLIER'
    print(f"  we emit {ni:>3} insns @ {ai:08X}; ROM has {nd:>3} matching @ {ad:08X} "
          f"({d}, {sm*100:.0f}% same)  -> swapped if/else arm")
if not hits: print("  none")
