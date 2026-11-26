"""Every aligned branch/jump, with how far its target is off.

A branch immediate counts INSTRUCTIONS from the delay slot, so if the same
branch encodes 159 in the ROM and 165 here, the block it skips is 6
instructions too long in our build. That is a direct, per-site measurement of
where code is missing or extra -- independent of the LCS, which can only say
"these words did not pair up".

delta > 0 : our block is that many instructions TOO LONG
delta < 0 : TOO SHORT (missing code)
"""
import os, re, difflib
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
def br_imm(w):
    """signed instruction displacement of a conditional branch, else None"""
    op=w>>26
    if op in (4,5,6,7,1) or (op==17 and ((w>>21)&31)==8):
        i=w&0xFFFF
        return i-0x10000 if i>=0x8000 else i
    return None
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
rows=[]
for i,j,n in sm.get_matching_blocks():
    for k in range(n):
        a,rw=rom[i+k]; mw=mine[j+k]
        if (rw>>26)!=(mw>>26): continue
        ri,mi=br_imm(rw),br_imm(mw)
        if ri is None or mi is None: continue
        if ri==mi: continue
        rows.append((a,ri,mi,mi-ri))
RANGES=[]
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ranges.txt')):
    p=line.split()
    if len(p)==4 and p[0]!='case(s)':
        try: RANGES.append((p[0],int(p[1],16),int(p[2],16)))
        except ValueError: pass
RANGES.append(('head',0x8016A058,0x8016A874)); RANGES.append(('tail',0x80171480,0x80171924))
def owner(a):
    for n,lo,hi in RANGES:
        if lo<=a<hi: return n
    return '?'
LIM=int(os.environ.get('LIM','120'))
rows=[r for r in rows if abs(r[3])<=LIM]     # long-range = different target, not a size error
rows.sort(key=lambda r:r[0])                 # earliest first: drift is cumulative
print(f"{len(rows)} local branches with a size error (|delta| <= {LIM})\n")
print(f"{'vram':>10s}{'case':>8s}{'ROM':>7s}{'ours':>7s}{'delta':>7s}")
for a,ri,mi,d in rows[:40]:
    print(f"  {a:08X}{owner(a):>8s}{ri:7d}{mi:7d}{d:+7d}")
import collections
c=collections.Counter(owner(a) for a,_,_,_ in rows)
print("\nby case:", ', '.join(f"{k}:{v}" for k,v in c.most_common(10)))
