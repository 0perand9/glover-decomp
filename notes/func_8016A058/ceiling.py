"""How much of the function is merely SHIFTED, and what is the payoff for
removing drift earliest-first?

For every ROM word: its current alignment offset, and whether its aligned
partner is bit-identical. Words that are exact-once-aligned but sitting at a
nonzero offset are pure cascade -- they cost nothing to fix individually and
all come back the moment the drift upstream of them is closed.
"""
import os, re, difflib, collections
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
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
pair={}
for i,j,n in sm.get_matching_blocks():
    for k in range(n): pair[i+k]=j+k
exact_aligned=shifted=0
off_hist=collections.Counter()
for i,(a,w) in enumerate(rom):
    j=pair.get(i)
    if j is None: continue
    if w!=mine[j]: continue
    exact_aligned+=1
    off=j-i
    off_hist[off]+=1
    if off!=0: shifted+=1
print(f"words bit-identical once aligned : {exact_aligned}")
print(f"  of those, already at offset 0  : {off_hist[0]}   <- today's absolute score")
print(f"  of those, merely SHIFTED       : {shifted}   <- recovered by closing upstream drift")
print("\noffset distribution of the correct words:")
for off,n in sorted(off_hist.items(), key=lambda kv:-kv[1])[:12]:
    print(f"   offset {off:+5d} : {n:5d} words")
print(f"\nCEILING if all drift were closed: {exact_aligned}/{len(rom)} = {exact_aligned/len(rom)*100:.1f}%")
