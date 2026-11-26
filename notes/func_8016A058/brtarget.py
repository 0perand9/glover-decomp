"""brtarget.py -- audit the "branch-len" class: does each differing branch/jump
go to the SAME place as the ROM's, or to a different one?

A row is "branch-len" when ROM and ours are the same branch opcode with a
different displacement/target.  That is self-fixing only if both targets are
the same instruction in the alignment.  This lists the rows where they are
not (the branch reaches different code: a missing call, a different copy of a
duplicated block, ...).  Run:  w brt
"""
import os, re, difflib
import rabbitizer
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
def isbr(w):
    op=w>>26
    return op in (2,3,4,5,6,7,20,21,22,23) or op==1 or (op==17 and ((w>>21)&31)==8)
def target(w, addr):
    op=w>>26
    if op in (2,3): return (addr & 0xF0000000) | ((w & 0x03FFFFFF) << 2)
    d=w&0xFFFF
    if d & 0x8000: d -= 0x10000
    return addr + 4 + (d << 2)

pat=re.compile(r'/\* [0-9A-F]+ (801[67][0-9A-F]{4}) ([0-9A-F]{8}) \*/')
rom=[]
for l in open('asm/nonmatchings/code_80165340/func_8016A058.s'):
    m=pat.search(l)
    if m: rom.append((int(m.group(1),16),int(m.group(2),16)))
blob=open(os.path.join(os.environ['TMPD'],'y.bin'),'rb').read()
mine=[int.from_bytes(blob[4*i:4*i+4],'big') for i in range(len(blob)//4)]
BASE=rom[0][0]
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
m2r={}            # our index -> set of acceptable ROM indices
pairs=[]
for tag,i1,i2,j1,j2 in sm.get_opcodes():
    n=max(i2-i1,j2-j1)
    for k in range(j2-j1):
        acc={i1+k} if i1+k<i2 else set()
        # an unmatched run: any ROM row of the run, or the row after it
        if tag!='equal':
            acc |= set(range(i1,i2+1))
        m2r[j1+k]=acc
    if tag in ('equal','replace'):
        for k in range(min(i2-i1,j2-j1)):
            pairs.append((i1+k,j1+k))
m2r[len(mine)]={len(rom)}
bad=0; tot=0
for i,j in pairs:
    ra,rw=rom[i]; mw=mine[j]
    if rw==mw or not (isbr(rw) and isbr(mw) and (rw>>26)==(mw>>26)): continue
    tot+=1
    rt=target(rw,ra); mt=target(mw,BASE+4*j)
    ri=(rt-BASE)//4; mj=(mt-BASE)//4
    if not (0<=ri<=len(rom)) or not (0<=mj<=len(mine)):
        continue
    if ri in m2r.get(mj,set()): continue
    bad+=1
    exp=sorted(m2r.get(mj,set()))
    where=f"{BASE+4*exp[0]:08X}" if exp else "?"
    print(f"{ra:08X}  {str(rabbitizer.Instruction(rw,vram=ra)):<44s} ROM -> {rt:08X}   ours -> code aligned with ROM {where}")
print(f"\n{tot} differing branch rows, {bad} reach different code")
