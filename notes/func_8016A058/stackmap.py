"""Pair every $sp-relative access with its aligned counterpart and report the
offset delta. Constant runs of delta are one contiguous block of locals; the
points where the delta CHANGES are variable boundaries, and the size of the
change is how much storage is missing (or extra) before that point.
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
def sp_off(w):
    """offset if this is an $sp-relative local access (not the frame adjust)"""
    op,rs,rt,imm=w>>26,(w>>21)&31,(w>>16)&31,w&0xFFFF
    if rs!=SP: return None
    if op in (8,9) and rt==SP: return None          # addiu $sp,$sp,N
    if op in MEM or op in (8,9):
        return imm if imm<0x8000 else imm-0x10000
    return None
pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16), int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
pairs=[]
for i,j,n in sm.get_matching_blocks():
    for k in range(n):
        a,rw=rom[i+k]; mw=mine[j+k]
        ro,mo=sp_off(rw),sp_off(mw)
        if ro is None or mo is None: continue
        if (rw>>26)!=(mw>>26): continue            # same access kind only
        pairs.append((a,ro,mo,mo-ro))
print(f"{len(pairs)} aligned $sp accesses\n")
d=collections.Counter(p[3] for p in pairs)
print("delta (mine - ROM) distribution:")
for k,v in sorted(d.items()): print(f"   {k:+#7x}  {v:5d} accesses")
print("\nsites where the offset DISAGREES:")
for a,ro,mo,dd in pairs:
    if dd: print(f"   {a:08X}  ROM {ro:#5x}  mine {mo:#5x}   {dd:+#x}")
print("\nROM offset -> the my-offsets it maps to:")
byrom=collections.defaultdict(collections.Counter)
for a,ro,mo,dd in pairs: byrom[ro][mo]+=1
for ro in sorted(byrom):
    m=', '.join(f"{mo:#x}(x{c})" for mo,c in sorted(byrom[ro].items()))
    print(f"   ROM {ro:#5x} -> {m}")
