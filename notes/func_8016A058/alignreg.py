"""How good are the registers ONCE POSITIONAL DRIFT IS REMOVED?

regmap.py compares by absolute index, so a case that is N words short drags
every later case to ~0% regardless of its own quality. This aligns first --
LCS over secdiff's schema keys, exactly as secdiff.py does -- and then, inside
each ALIGNED block, asks how many words are bit-identical.

  aligned-exact = of the words the aligner says correspond, how many are
                  already byte-for-byte correct (registers, offsets and all)

That isolates register/immediate correctness from missing-code drift.
"""
import os, re, difflib, collections
SP, GP, AT = 29, 28, 1
MEM   = {32,33,34,35,36,37,38,40,41,42,43,46,49,53,55,57,61,63}
IMMOP = {8,9,10,11,12,13,14}
def is_frame(w):
    op, rs, rt = w >> 26, (w >> 21) & 31, (w >> 16) & 31
    if op in (8, 9) and rs == SP and rt == SP: return True
    if op in MEM and rs == SP and not (8 <= rt <= 15): return True
    return False
def key(w):
    op, rs, rt, imm = w >> 26, (w >> 21) & 31, (w >> 16) & 31, w & 0xFFFF
    if op == 0:            return (0, w & 0x3F)
    if op == 1:            return (1, rt)
    if op in (2, 3):       return (op,)
    if op == 15:           return (15,)
    if op in (4, 5, 6, 7): return (op,)
    if op == 17:           return (17, rs, 0 if rs == 8 else w & 0x3F)
    if op in MEM:   return (op,) if rs in (SP, GP, AT) else (op, imm)
    if op in IMMOP: return (op,) if rs in (SP, GP, AT) else (op, imm)
    return (op, imm)
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
romf=[(a,w) for a,w in rom if not is_frame(w) and w!=0x03E00008]
minef=[w for w in mine if not is_frame(w) and w!=0x03E00008]
A=[key(w) for _,w in romf]; B=[key(w) for w in minef]
RANGES=[]
for line in open(os.path.join(os.path.dirname(os.path.abspath(__file__)),'ranges.txt')):
    p=line.split()
    if len(p)==4 and p[0]!='case(s)':
        try: RANGES.append((p[0], int(p[1],16), int(p[2],16)))
        except ValueError: pass
RANGES.append(('head',0x8016A058,0x8016A874)); RANGES.append(('tail',0x80171480,0x80171924))
def owner(a):
    for n,lo,hi in RANGES:
        if lo<=a<hi: return n
    return '?'
sm=difflib.SequenceMatcher(None, A, B, autojunk=False)
al=collections.Counter(); ex=collections.Counter(); tot=collections.Counter()
for a,w in romf: tot[owner(a)] += 1
for i,j,n in sm.get_matching_blocks():
    for k in range(n):
        o=owner(romf[i+k][0]); al[o]+=1
        if romf[i+k][1]==minef[j+k]: ex[o]+=1
print(f"{'case':8s}{'words':>6s}{'aligned':>9s}{'exact-of-aligned':>18s}")
for o in sorted(tot, key=lambda k:-tot[k]):
    if tot[o]<20: continue
    a=al[o]
    print(f"{o:8s}{tot[o]:6d}{a/tot[o]*100:8.0f}%{(ex[o]/a*100 if a else 0):17.0f}%")
T=sum(tot.values()); AL=sum(al.values()); EX=sum(ex.values())
print(f"\n{'ALL':8s}{T:6d}{AL/T*100:8.1f}%{EX/AL*100:17.1f}%   ({EX} words already byte-correct once aligned)")
