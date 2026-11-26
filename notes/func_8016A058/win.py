import os,re,difflib,sys
import rabbitizer
LO,HI=int(sys.argv[1],16),int(sys.argv[2],16)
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
A=[key(w) for _,w in rom]; B=[key(w) for w in mine]
sm=difflib.SequenceMatcher(None,A,B,autojunk=False)
nr=nm=0
for tag,i1,i2,j1,j2 in sm.get_opcodes():
    # window test: an insert has no ROM rows of its own, so judge it by the
    # ROM position it sits at (i1)
    anchor = rom[i1][0] if i1 < len(rom) else rom[-1][0]
    inwin = (LO <= anchor < HI) if tag == 'insert' else \
            any(LO <= rom[i][0] < HI for i in range(i1, min(i2, len(rom))))
    if not inwin: continue
    for k in range(max(i2-i1,j2-j1)):
        r=rom[i1+k] if i1+k<i2 else None
        m=mine[j1+k] if j1+k<j2 else None
        if r and not (LO<=r[0]<HI): continue
        if r: nr+=1
        if m is not None: nm+=1
        a=r[0] if r else 0
        L=f"{r[1]:08X} {rabbitizer.Instruction(r[1],vram=a)}" if r else " "*44
        R=f"{m:08X} {rabbitizer.Instruction(m,vram=a)}" if m is not None else ""
        mark='  ' if (r and m is not None and r[1]==m) else ('->' if (r and m is not None) else ('- ' if r else '+ '))
        print(f"{mark} {a:08X}  {L:<46s} {R}")
print(f"\nROM {nr} instructions, ours {nm}")
