"""Cumulative drift profile: (my index - ROM index) along the function.

Drift is cumulative -- a word missing at 0x8016A100 shifts every one of the
7,000 words after it, so the ABSOLUTE byte score is dominated by the EARLIEST
holes, not the total count. This prints where the running offset steps, so the
few fixes with the largest downstream payoff are visible.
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
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
# NOTE: no frame filter here -- we want true indices, not filtered ones
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
ops=sm.get_opcodes()
run=0; steps=[]
for tag,i1,i2,j1,j2 in ops:
    if tag=='equal': continue
    d=(j2-j1)-(i2-i1)
    if d: steps.append((rom[i1][0], d, run, run+d)); run+=d
print(f"{'vram':>10s}{'step':>7s}{'offset after':>14s}")
for a,d,before,after in steps:
    if abs(d)>=1: print(f"  {a:08X}{d:+7d}{after:+14d}")
print(f"\nfinal offset {run:+d}   ({len([s for s in steps if abs(s[1])>=3])} steps of >=3 words)")
tot=sum(abs(s[1]) for s in steps)
print(f"total |drift| {tot} across {len(steps)} steps")
